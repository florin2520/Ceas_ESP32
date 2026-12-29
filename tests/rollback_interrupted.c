#include "esp_ota_ops.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

void __real_boot_check_begin(void);

// Exclusiv pentru T7.06. Menținem aplicația în curs de validare.
void __wrap_boot_check_begin(void)
{
    __real_boot_check_begin();
    esp_ota_img_states_t state;
    if (esp_ota_get_state_partition(esp_ota_get_running_partition(), &state) == ESP_OK &&
        state == ESP_OTA_IMG_PENDING_VERIFY) {
        ESP_LOGW("test_ota", "T7.06: validare amanata 30 s");
        vTaskDelay(pdMS_TO_TICKS(30000));
    }
}
