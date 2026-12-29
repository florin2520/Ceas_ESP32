#include <inttypes.h>

#include "board.h"
#include "clock_tasks.h"
#include "boot_check.h"
#include "esp_app_desc.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_timer.h"

static const char *const TAG = "ceas";
static const int64_t BOOT_DIAGNOSTIC_US = 5000000;
static esp_timer_handle_t boot_timer;

static void log_boot_diagnostic(void *arg)
{
    const esp_partition_t *partition = arg;
    const esp_app_desc_t *app = esp_app_get_description();
    const int64_t uptime_ms = esp_timer_get_time() / 1000;

    if (partition != NULL) {
        ESP_LOGI(TAG, "Diagnostic %s %s | %" PRId64 " ms | %s @ 0x%" PRIx32,
                 app->project_name, app->version, uptime_ms, partition->label, partition->address);
    } else {
        ESP_LOGW(TAG, "Diagnostic %s %s | %" PRId64 " ms | partiție necunoscută",
                 app->project_name, app->version, uptime_ms);
    }

    ESP_ERROR_CHECK_WITHOUT_ABORT(esp_timer_delete(boot_timer));
    boot_timer = NULL;
}

static esp_err_t schedule_boot_diagnostic(void)
{
    // Descriptorul partiției rămâne valid și după revenirea din app_main().
    const esp_timer_create_args_t args = {
        .callback = log_boot_diagnostic,
        .arg = (void *)esp_ota_get_running_partition(),
        .dispatch_method = ESP_TIMER_TASK,
        .name = "boot_diag",
    };
    esp_err_t err = esp_timer_create(&args, &boot_timer);
    if (err != ESP_OK) {
        return err;
    }

    // După realimentare, Windows poate reconecta adaptorul USB după primul mesaj.
    const int64_t remaining_us = BOOT_DIAGNOSTIC_US - esp_timer_get_time();
    err = esp_timer_start_once(boot_timer, remaining_us > 0 ? remaining_us : 1);
    if (err != ESP_OK) {
        ESP_ERROR_CHECK_WITHOUT_ABORT(esp_timer_delete(boot_timer));
        boot_timer = NULL;
    }
    return err;
}

void app_main(void)
{
    const esp_err_t err = board_init();
    boot_check_begin();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Inițializarea plăcii a eșuat (%s)", esp_err_to_name(err));
        boot_check_finish(err);
        return;
    }

    const esp_app_desc_t *app = esp_app_get_description();
    ESP_LOGI(TAG, "%s %s", app->project_name, app->version);

    const esp_err_t diagnostic_err = schedule_boot_diagnostic();
    if (diagnostic_err != ESP_OK) {
        ESP_LOGW(TAG, "Programarea diagnosticului a eșuat (%s)", esp_err_to_name(diagnostic_err));
    }

    const esp_err_t tasks_err = clock_tasks_start();
    if (tasks_err != ESP_OK) {
        ESP_LOGE(TAG, "Pornirea sarcinilor ceasului a eșuat (%s)", esp_err_to_name(tasks_err));
    }
    boot_check_finish(tasks_err);
}
