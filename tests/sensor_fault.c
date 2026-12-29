#include "board_wire.h"
#include "connectivity.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "test_session.h"
#include <stdatomic.h>

// V-34/V-35: numai imaginea temporară, fără comenzi web de scriere.
static atomic_bool inject;
static atomic_uint failures;

#ifdef SENSOR_FAULT_QEMU
void __wrap_board_buttons_read(bool *sw1, bool *sw2)
{
    *sw1 = *sw2 = false;
}

esp_err_t __wrap_board_wire_init(void) { return ESP_OK; }
void __wrap_board_wire_write(uint8_t value) {}
bool __wrap_board_wire_ready(void) { return true; }
uint8_t __wrap_board_wire_read(void)
{
    static const uint8_t bytes[] = {0x91, 1, 75, 70, 127, 255, 12, 16, 112};
    static unsigned pos;
    return bytes[pos++ % sizeof(bytes)];
}
bool __wrap_connectivity_time_snapshot(struct tm *local, bool *connected)
{
    *local = (struct tm){.tm_hour = 12, .tm_mday = 1};
    *connected = true;
    return true;
}
#else
esp_err_t __real_board_wire_reset(void);
#endif

esp_err_t __wrap_board_wire_reset(void)
{
    if (atomic_load(&inject) && atomic_load(&failures) < 4) {
        unsigned count = atomic_fetch_add(&failures, 1) + 1;
        ESP_LOGI("V35", "Absenta simulata %u/4", count);
        return ESP_ERR_NOT_FOUND;
    }
#ifdef SENSOR_FAULT_QEMU
    return ESP_OK;
#else
    return __real_board_wire_reset();
#endif
}

bool __real_test_session_poll(int64_t now, bool allowed, bool cancel);
bool __wrap_test_session_poll(int64_t now, bool allowed, bool cancel)
{
    static uint32_t ticket;
    if (atomic_load(&inject) && atomic_load(&failures) && !ticket)
        ticket = test_session_request(TEST_TEMPERATURE, now);
    if (ticket && test_session_busy()) {
        test_session_command(ticket, now, false);
        allowed = true;
    }
    return __real_test_session_poll(now, allowed, cancel);
}

void __real_boot_check_finish(esp_err_t startup_error);
void __wrap_boot_check_finish(esp_err_t startup_error)
{
    esp_ota_img_states_t state;
    if (startup_error == ESP_OK &&
        esp_ota_get_state_partition(esp_ota_get_running_partition(), &state) == ESP_OK &&
        state == ESP_OTA_IMG_PENDING_VERIFY && esp_ota_check_rollback_is_possible()) {
        const int64_t deadline = esp_timer_get_time() + 120000000;
        struct tm local;
        bool online;
        while (esp_timer_get_time() < deadline) {
            if (connectivity_time_snapshot(&local, &online) && online) {
#ifndef SENSOR_FAULT_QEMU
                vTaskDelay(pdMS_TO_TICKS(20000));
#endif
                atomic_store(&inject, true);
                break;
            }
            vTaskDelay(pdMS_TO_TICKS(100));
        }
        while (esp_timer_get_time() < deadline && atomic_load(&failures) < 4)
            vTaskDelay(pdMS_TO_TICKS(100));
        const test_result_t result = test_session_snapshot();
        ESP_LOGI("V35", "Test %u, stare %u, eroare %s, valid %d", result.id,
                 (unsigned)result.state, esp_err_to_name(result.error), result.value_valid);
        if (result.state == TEST_FAILED && result.error == ESP_ERR_NOT_FOUND && !result.value_valid)
            ESP_LOGI("V35", "Test DS18B20 indisponibil confirmat");
        vTaskDelay(pdMS_TO_TICKS(20000));
    }
    // Imaginea nu devine permanentă, nici dacă rețeaua nu este disponibilă.
    __real_boot_check_finish(ESP_FAIL);
}
