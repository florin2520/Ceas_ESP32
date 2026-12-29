#include "boot_check.h"
#include "connectivity.h"
#include "esp_ota_ops.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdatomic.h>

static const char *const TAG = "boot_check";
enum { BOOT_TIMEOUT_US = 8000000 };
typedef enum { CHECK_NONE, CHECK_BASELINE, CHECK_PENDING } check_mode_t;
static atomic_int mode;
static atomic_uint ready, failures;
static atomic_int first_error;
static bool baseline_missing;
static const esp_partition_t *running;
static const unsigned core_checks = BOOT_SETTINGS | BOOT_STORAGE | BOOT_CONTROL | BOOT_IO |
                                    BOOT_SENSOR | BOOT_BUTTONS | BOOT_OTA_CHANNEL;

void boot_check_begin(void)
{
    running = esp_ota_get_running_partition();
    if (!running || (running->subtype != ESP_PARTITION_SUBTYPE_APP_OTA_0 &&
                     running->subtype != ESP_PARTITION_SUBTYPE_APP_OTA_1)) return;
    esp_ota_img_states_t state;
    esp_err_t err = esp_ota_get_state_partition(running, &state);
    check_mode_t detected = CHECK_NONE;
    if (err == ESP_OK && (state == ESP_OTA_IMG_PENDING_VERIFY || state == ESP_OTA_IMG_NEW))
        detected = CHECK_PENDING;
    else if (err == ESP_ERR_NOT_FOUND || (err == ESP_OK && state == ESP_OTA_IMG_UNDEFINED)) {
        detected = CHECK_BASELINE;
        baseline_missing = err == ESP_ERR_NOT_FOUND;
    } else if (err != ESP_OK || state != ESP_OTA_IMG_VALID) {
        ESP_LOGW(TAG, "Stare OTA neconfirmabila; verificati instalarea USB");
    }
    if (detected != CHECK_NONE) {
        atomic_store(&ready, 0);
        atomic_store(&failures, 0);
        atomic_store(&first_error, ESP_OK);
        atomic_store(&mode, detected);
        connectivity_set_maintenance_blocked(true);
        ESP_LOGI(TAG, "Autotest OTA %s", detected == CHECK_PENDING ? "pending" : "baza");
    }
}

bool boot_check_in_progress(void)
{
    return atomic_load(&mode) != CHECK_NONE;
}

void boot_check_report(unsigned check, esp_err_t error)
{
    check_mode_t current = atomic_load(&mode);
    if (current == CHECK_NONE || (current == CHECK_BASELINE && check == BOOT_NETWORK)) return;
    if (error == ESP_OK) atomic_fetch_or(&ready, check);
    else {
        int expected = ESP_OK;
        atomic_compare_exchange_strong(&first_error, &expected, error);
        atomic_fetch_or(&failures, check);
    }
}

static esp_err_t wait_local(check_mode_t current, esp_err_t startup_error)
{
    if (startup_error != ESP_OK) return startup_error;
    const unsigned required = core_checks | (current == CHECK_PENDING ? BOOT_NETWORK : 0);
    const int64_t deadline = esp_timer_get_time() + BOOT_TIMEOUT_US;
    do {
        if (atomic_load(&failures)) return atomic_load(&first_error);
        if ((atomic_load(&ready) & required) == required) {
            // Inițializarea driverului este locală. Asocierea, IP-ul și NTP nu sunt criterii.
            esp_err_t driver = current == CHECK_PENDING ? connectivity_driver_status() : ESP_OK;
            if (driver != ESP_ERR_NOT_FINISHED) return driver;
        }
        vTaskDelay(pdMS_TO_TICKS(50));
    } while (esp_timer_get_time() < deadline);
    return ESP_ERR_TIMEOUT;
}

static esp_err_t confirm(check_mode_t current)
{
    if (current == CHECK_BASELINE && baseline_missing) {
        const esp_partition_t *boot = esp_ota_get_boot_partition();
        if (!boot || boot->address != running->address) return ESP_ERR_INVALID_STATE;
        // Instalarea USB poate avea otadata gol. Creează înregistrarea pentru baza verificată.
        esp_err_t err = esp_ota_set_boot_partition(running);
        if (err != ESP_OK) return err;
    }
    return esp_ota_mark_app_valid_cancel_rollback();
}

void boot_check_finish(esp_err_t startup_error)
{
    check_mode_t current = atomic_load(&mode);
    if (current == CHECK_NONE) return;
    esp_err_t err = wait_local(current, startup_error);
    if (err == ESP_OK) err = confirm(current);
    if (err == ESP_OK) {
        ESP_LOGI(TAG, "Autotest OTA confirmat (%s)", running->label);
    } else {
        ESP_LOGW(TAG, "Autotest OTA esuat (%s), verificari 0x%x, erori 0x%x",
                 esp_err_to_name(err), atomic_load(&ready), atomic_load(&failures));
        if (current == CHECK_PENDING) {
            if (esp_ota_check_rollback_is_possible()) {
                ESP_LOGW(TAG, "Autotest OTA: revenire la versiunea anterioara");
                err = esp_ota_mark_app_invalid_rollback_and_reboot();
                ESP_LOGW(TAG, "Comanda rollback a revenit (%s)", esp_err_to_name(err));
                // O repornire a unei aplicații PENDING_VERIFY permite bootloaderului revenirea.
                if (esp_ota_check_rollback_is_possible()) esp_restart();
            }
            ESP_LOGW(TAG, "Rollback indisponibil; recuperare USB necesara");
        }
    }
    atomic_store(&mode, CHECK_NONE);
    connectivity_set_maintenance_blocked(false);
}
