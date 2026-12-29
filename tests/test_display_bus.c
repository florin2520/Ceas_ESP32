// QEMU execută task-urile reale. Simulăm numai răspunsurile driverului I2C și timpul de reîncercare.
#include <assert.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

#include "board_pins.h"
#include "clock_core.h"
#include "clock_io.h"
#include "driver/i2c_master.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#ifdef NDEBUG
#error "Proba de magistrală necesită aserțiuni active."
#endif

static atomic_uint control_steps;
static bool oe_preloaded;
static bool oe_enabled;
static unsigned opens;
static unsigned resets;
static unsigned probes;
static unsigned cycle;
static int fake_bus;
static bool full_scan;
static unsigned full_scan_probes;

bool __real_clock_core_take_frame(clock_core_t *, output_frame_t *);
bool __wrap_clock_core_take_frame(clock_core_t *core, output_frame_t *frame)
{
    atomic_fetch_add(&control_steps, 1);
    return __real_clock_core_take_frame(core, frame);
}

esp_err_t __real_gpio_set_level(gpio_num_t, uint32_t);
esp_err_t __wrap_gpio_set_level(gpio_num_t pin, uint32_t level)
{
    if (pin == BOARD_DISPLAY_OE_GPIO) {
        assert(level == 1);
        oe_preloaded = true;
    }
    return __real_gpio_set_level(pin, level);
}

esp_err_t __real_gpio_config(const gpio_config_t *);
esp_err_t __wrap_gpio_config(const gpio_config_t *config)
{
    if (config->pin_bit_mask & (1ULL << BOARD_DISPLAY_OE_GPIO)) {
        assert(oe_preloaded && config->mode == GPIO_MODE_OUTPUT);
        oe_enabled = true;
    }
    return __real_gpio_config(config);
}

esp_err_t __wrap_i2c_new_master_bus(const i2c_master_bus_config_t *config,
                                    i2c_master_bus_handle_t *bus)
{
    assert(oe_enabled && config->sda_io_num == BOARD_I2C_SDA_GPIO);
    assert(config->scl_io_num == BOARD_I2C_SCL_GPIO && !config->flags.enable_internal_pullup);
    if (++opens == 1) {
        return ESP_ERR_NOT_FOUND;  // Controler indisponibil, caz diferit de NACK.
    }
    *bus = (i2c_master_bus_handle_t)&fake_bus;
    return ESP_OK;
}

esp_err_t __wrap_i2c_master_bus_reset(i2c_master_bus_handle_t bus)
{
    assert(bus == (i2c_master_bus_handle_t)&fake_bus);
    return ++resets == 1 ? ESP_FAIL : ESP_OK;
}

esp_err_t __wrap_i2c_master_probe(i2c_master_bus_handle_t bus, uint16_t address, int timeout_ms)
{
    assert(bus == (i2c_master_bus_handle_t)&fake_bus);
    if (full_scan) {
        assert(timeout_ms == 40 && address == 0x08 + full_scan_probes++);
        return address == 0x20 || address == 0x70 || address == 0x77 ? ESP_OK : ESP_ERR_NOT_FOUND;
    }
    assert(timeout_ms == 40 && address == 0x70 + probes && address <= 0x77);
    ++probes;
    if (cycle >= 9 && cycle <= 11) {
        return ESP_ERR_TIMEOUT;
    }
    if (cycle == 2) {
        if (address == 0x70) {
            return ESP_OK;  // Acest răspuns parțial trebuie ignorat.
        }
        const unsigned before = atomic_load(&control_steps);
        vTaskDelay(pdMS_TO_TICKS(timeout_ms));
        assert(atomic_load(&control_steps) > before);
        return ESP_ERR_TIMEOUT;
    }
    if (cycle >= 18) return address == 0x70 ? ESP_OK : ESP_ERR_NOT_FOUND;
    if (cycle == 7) {
        return (address == 0x71 || address == 0x77) ? ESP_OK : ESP_ERR_NOT_FOUND;
    }
    return cycle >= 4 && address == 0x73 ? ESP_OK : ESP_ERR_NOT_FOUND;
}

static unsigned writes;
esp_err_t __wrap_i2c_master_bus_add_device(i2c_master_bus_handle_t bus,
    const i2c_device_config_t *cfg, i2c_master_dev_handle_t *dev)
{
    assert(cycle == 18 && cfg->device_address == 0x70 && cfg->scl_speed_hz == 100000);
    *dev = (void *)&fake_bus;
    return ESP_OK;
}

esp_err_t __wrap_i2c_master_transmit(i2c_master_dev_handle_t dev, const uint8_t *data,
                                    size_t count, int timeout)
{
    const uint8_t sequence[] = {0x21,0x80,0xe0,0,0x81,0,0x21,0x80,0xe0,0,0x81};
    assert(timeout == 40 && writes < sizeof(sequence) && data[0] == sequence[writes]);
    assert(count == (data[0] ? 1 : 17));
    if (writes == 9) assert(data[2] == 4);
    return writes++ == 5 ? ESP_ERR_TIMEOUT : ESP_OK;
}

void __real_clock_io_poll_display(int64_t, const clock_io_t *);
void __wrap_clock_io_poll_display(int64_t now_us, const clock_io_t *io)
{
    assert(strcmp(pcTaskGetName(NULL), "io_task") == 0);
    if (cycle != 0) {
        return;
    }
    // Timp injectat. Răspunsul stabil de la 4 s se repetă doar la 5 s.
    // Urmează două adrese simultane la 7 s și revenirea la una singură.
    now_us = 100000;
    // După trei timeout-uri consecutive nu mai acceptăm sondări timp de 5 s.
    const unsigned expected[] = {0, 8, 2, 0, 8, 8, 8, 8, 8, 1, 1, 1, 0, 0, 0, 0, 8, 8};
    for (; cycle < sizeof(expected) / sizeof(expected[0]); ++cycle) {
        probes = 0;
        __real_clock_io_poll_display(now_us, io);
        assert(probes == expected[cycle]);
        __real_clock_io_poll_display(now_us + 999999, io);
        assert(probes == expected[cycle]);
        now_us += 1000000;
    }
    assert(opens == 2 && resets == 5);
    probes = 0;
    clock_io_t test = *io;
    __real_clock_io_poll_display(now_us, &test);
    __real_clock_io_poll_display(now_us + 1, &test);
    assert(writes == 5);
    display_status_t status = clock_io_display_status();
    assert(status.ready && status.error == ESP_OK && status.responders == 1);
    full_scan = true;
    bus_scan_t scan;
    for (unsigned i = 0; i < 112; ++i) {
        scan = clock_io_scan_step(123);
        assert(scan.complete == (i == 111));
    }
    assert(scan.error == ESP_OK && full_scan_probes == 112);
    assert(scan.addresses[0x20 / 8] == 1 && scan.addresses[0x70 / 8] == 0x81);
    full_scan = false;
    test.display_ram[1] = 4;
    __real_clock_io_poll_display(now_us + 250000, &test);
    assert(writes == 6);
    status = clock_io_display_status();
    assert(!status.ready && status.error == ESP_ERR_TIMEOUT);
    probes = 0;
    __real_clock_io_poll_display(now_us + 1250000, &test);
    assert(writes == 11 && resets == 6);
    status = clock_io_display_status();
    assert(status.ready && status.error == ESP_OK && status.responders == 1);
    puts("SIM T1.02 OK");
}
