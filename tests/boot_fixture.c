#include "board.h"
#include "clock_tasks.h"
#include "connectivity.h"
#include "clock_io.h"
#include "sensors.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <assert.h>
#include <stdio.h>

// Perifericele radio nu sunt modelate în QEMU. Inițializarea locală este simulată.
esp_err_t __wrap_connectivity_start(esp_err_t *local)
{
    settings_store_t saved;
    assert(settings_store_load(&saved, "clock_settings") == ESP_OK && saved.active.revision == 17);
    assert(saved.active.value[2] == 8 && saved.active.value[4] == -5 && saved.active.value[10] == 1 &&
           saved.active.value[13] == 25 && saved.active.value[14] == 2);
    puts("SIM OTA NVS OK");
    if (local) *local = ESP_OK;
    return ESP_OK;
}

esp_err_t __wrap_connectivity_driver_status(void)
{
    return ESP_OK;
}

#ifndef SENSOR_FAULT_QEMU
bool __wrap_sensors_poll(temperature_state_t *state, int64_t now, sensor_sample_t *sample)
{
    if (now < state->next_us) return false;
    *sample = (sensor_sample_t){.timestamp_us = now, .error = ESP_ERR_NOT_FOUND};
    state->next_us = now + 10000000;
    return true;
}
#endif

esp_err_t __wrap_board_light_read(int *raw)
{
    *raw = 0;
    return ESP_ERR_NOT_SUPPORTED;
}

void __wrap_clock_io_poll_display(int64_t now, const clock_io_t *io)
{
    // Perifericul extern nu răspunde în această probă de pornire locală.
}

void __wrap_clock_io_separator(uint8_t pct)
{
}

esp_err_t __real_board_init(void);
esp_err_t __wrap_board_init(void)
{
    esp_err_t err = __real_board_init();
#ifdef BOOT_TEST_FAILURE
    if (err == ESP_OK) return ESP_FAIL;
#endif
    return err;
}

esp_err_t __real_clock_tasks_start(void);
esp_err_t __wrap_clock_tasks_start(void)
{
#ifdef BOOT_TEST_INTERRUPTED
    vTaskDelay(pdMS_TO_TICKS(30000));
#endif
    return __real_clock_tasks_start();
}
