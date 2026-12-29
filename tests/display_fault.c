#include "board_i2c.h"
#include "public_status.h"
#include "esp_ota_ops.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdatomic.h>
#include <string.h>

static atomic_bool inject;

#ifdef DISPLAY_FAULT_QEMU
static int fake_bus;
esp_err_t __wrap_board_display_bus_open(i2c_master_bus_handle_t *bus)
{
    *bus = (void *)&fake_bus;
    return ESP_OK;
}
esp_err_t __wrap_i2c_master_bus_reset(i2c_master_bus_handle_t bus) { return ESP_OK; }
esp_err_t __wrap_i2c_master_bus_add_device(i2c_master_bus_handle_t bus,
    const i2c_device_config_t *cfg, i2c_master_dev_handle_t *dev)
{
    *dev = (void *)&fake_bus;
    return ESP_OK;
}
esp_err_t __wrap_i2c_master_transmit(i2c_master_dev_handle_t dev, const uint8_t *data,
                                     size_t size, int timeout_ms) { return ESP_OK; }
#else
esp_err_t __real_i2c_master_probe(i2c_master_bus_handle_t bus, uint16_t address, int timeout_ms);
#endif

esp_err_t __wrap_i2c_master_probe(i2c_master_bus_handle_t bus, uint16_t address, int timeout_ms)
{
    if (address == 0x70 && atomic_load(&inject)) return ESP_ERR_TIMEOUT;
#ifdef DISPLAY_FAULT_QEMU
    return address == 0x70 ? ESP_OK : ESP_ERR_NOT_FOUND;
#else
    return __real_i2c_master_probe(bus, address, timeout_ms);
#endif
}

static void check_status(const char *expected)
{
    const display_status_t display = status_read_display();
    const control_status_t control = {0};
    char json[512];
    if (status_format_measurements(json, sizeof(json), esp_timer_get_time(), &control, &display) > 0 &&
        strstr(json, expected)) ESP_LOGI("V34", "HT16K33 %s", expected);
}

void __real_boot_check_finish(esp_err_t startup_error);
void __wrap_boot_check_finish(esp_err_t startup_error)
{
    esp_ota_img_states_t state;
    if (startup_error == ESP_OK &&
        esp_ota_get_state_partition(esp_ota_get_running_partition(), &state) == ESP_OK &&
        state == ESP_OTA_IMG_PENDING_VERIFY && esp_ota_check_rollback_is_possible()) {
#ifdef DISPLAY_FAULT_QEMU
        vTaskDelay(pdMS_TO_TICKS(2000));
#else
        vTaskDelay(pdMS_TO_TICKS(20000));
#endif
        if (status_read_display().ready) {
            atomic_store(&inject, true);
            vTaskDelay(pdMS_TO_TICKS(15000));
            check_status("\"ht16k33\":\"ESP_ERR_TIMEOUT\"");
            atomic_store(&inject, false);
            vTaskDelay(pdMS_TO_TICKS(8000));
            check_status("\"ht16k33\":\"OK\"");
#ifndef DISPLAY_FAULT_QEMU
            vTaskDelay(pdMS_TO_TICKS(12000));
#endif
        }
    }
    // Testul rămâne temporar. Bootloaderul reia slotul valid anterior.
    __real_boot_check_finish(ESP_FAIL);
}
