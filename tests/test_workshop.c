#include <assert.h>
#include <stdio.h>
#include "driver/i2c_master.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

esp_err_t workshop_run(void);
static unsigned scenario, writes, steps;
static int bus_token, dev_token;

esp_err_t __wrap_i2c_new_master_bus(const i2c_master_bus_config_t *config, i2c_master_bus_handle_t *bus)
{
    *bus = (void *)&bus_token;
    return ESP_OK;
}

esp_err_t __wrap_i2c_master_probe(i2c_master_bus_handle_t bus, uint16_t address, int timeout)
{
    assert(timeout == 40);
    if (scenario == 0) return ESP_ERR_NOT_FOUND;
    if (scenario == 1 && address == 0x71) return ESP_OK;
    if (scenario == 2 && address == 0x72) return ESP_ERR_TIMEOUT;
    return address == 0x70 ? ESP_OK : ESP_ERR_NOT_FOUND;
}

esp_err_t __wrap_i2c_master_bus_add_device(i2c_master_bus_handle_t bus,
    const i2c_device_config_t *config, i2c_master_dev_handle_t *dev)
{
    assert(scenario >= 3 && config->device_address == 0x70 && config->scl_speed_hz == 100000);
    *dev = (void *)&dev_token;
    return ESP_OK;
}

esp_err_t __wrap_i2c_master_transmit(i2c_master_dev_handle_t dev, const uint8_t *data,
                                    size_t count, int timeout)
{
    assert(timeout == 40);
    ++writes;
    if (scenario == 3 && writes == 6) return ESP_ERR_TIMEOUT;
    if (count == 1) {
        const uint8_t expected[] = {0x21, 0x80, 0xe0, 0, 0x81};
        assert(data[0] == (writes <= 5 ? expected[writes - 1] : 0x80));
        return ESP_OK;
    }
    assert(count == 17 && data[0] == 0);
    for (unsigned com = 0; com < 8; ++com) {
        const unsigned word = data[1 + com * 2] | (data[2 + com * 2] << 8);
        if (writes == 4) {
            assert(word == 0);
        } else if (steps < 32) {
            assert(word == (com == 3 - steps / 8 ? 8U << (steps % 8) : 0));
        } else {
            const unsigned letters[8] = {0, 0xf0, 0x370, 0x2a0};
            assert(word == letters[com]);
        }
    }
    if (writes != 4) ++steps;
    return ESP_OK;
}

esp_err_t __wrap_i2c_master_bus_rm_device(i2c_master_dev_handle_t dev) { return ESP_OK; }
esp_err_t __wrap_i2c_del_master_bus(i2c_master_bus_handle_t bus) { return ESP_OK; }

void __real_vTaskDelay(TickType_t ticks);
void __wrap_vTaskDelay(TickType_t ticks)
{
    if (ticks != pdMS_TO_TICKS(1000) && ticks != pdMS_TO_TICKS(5000)) __real_vTaskDelay(ticks);
}

esp_err_t __wrap_clock_tasks_start(void)
{
    const esp_err_t expected[] = {ESP_ERR_NOT_FOUND, ESP_ERR_INVALID_STATE,
                                  ESP_ERR_TIMEOUT, ESP_ERR_TIMEOUT, ESP_OK};
    for (scenario = 0; scenario < 5; ++scenario) {
        writes = steps = 0;
        assert(workshop_run() == expected[scenario]);
        assert(writes == (scenario < 3 ? 0 : scenario == 3 ? 7 : 39));
    }
    assert(steps == 33);
    puts("SIM ATELIER OK");
    return ESP_OK;
}
