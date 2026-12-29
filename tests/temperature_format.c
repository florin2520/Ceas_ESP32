#include "clock_core.h"
#include "clock_io.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// V-18 și V-20. Valorile sunt injectate doar în formatarea temperaturii.
static const struct {
    int16_t raw, offset;
} samples[] = {
    {-144, -4}, {-144, -6}, {-144, -4}, // −9,4, −9,6, −9,4
    {-240, 0}, {-16, 0}, {0, 0}, {144, 0}, {160, 0},
    {376, -1}, {376, 0}, {-56, 1}, {-56, 0}, {0, -4},
};

esp_err_t __wrap_clock_tasks_start(void)
{
    esp_ota_img_states_t state;
    if (esp_ota_get_state_partition(esp_ota_get_running_partition(), &state) != ESP_OK ||
        state != ESP_OTA_IMG_PENDING_VERIFY || !esp_ota_check_rollback_is_possible()) {
        return ESP_ERR_INVALID_STATE;
    }

    clock_core_t core;
    clock_io_t io;
    clock_core_init(&core);
    clock_io_init(&io);
    clock_core_select(&core, CLOCK_PAGE_TEMPERATURE);
    const struct tm local = {0};
    for (unsigned pass = 0; pass < 2; ++pass) {
        for (unsigned i = 0; i < sizeof(samples) / sizeof(samples[0]); ++i) {
            const int64_t now = esp_timer_get_time();
            clock_core_set_temperature(&core, true, samples[i].raw, samples[i].offset);
            clock_core_step(&core, now, &local, true);
            core.frame.brightness = 8;
            if (!clock_io_apply(&io, &core.frame, now)) return ESP_ERR_INVALID_STATE;
#ifdef TEMPERATURE_FORMAT_QEMU
            ESP_LOGI("V18", "FRAME %02x%02x%02x%02x", io.current.segments[0],
                     io.current.segments[1], io.current.segments[2], io.current.segments[3]);
            vTaskDelay(pdMS_TO_TICKS(50));
#else
            clock_io_poll_display(now, &io);
            if (!clock_io_display_status().ready) return ESP_ERR_NOT_FOUND;
            vTaskDelay(pdMS_TO_TICKS(3000));
#endif
        }
    }
    // Nu validăm imaginea temporară. Autotestul normal revine la slotul anterior.
    ESP_LOGI("V18", "Secventa completa, revenire controlata");
    return ESP_FAIL;
}
