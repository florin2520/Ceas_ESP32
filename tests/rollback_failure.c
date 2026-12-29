#include "esp_err.h"
#include "esp_log.h"

esp_err_t __real_board_init(void);

// Exclusiv pentru T7.06. Păstrăm inițializarea GPIO înainte de eroarea simulată.
esp_err_t __wrap_board_init(void)
{
    const esp_err_t result = __real_board_init();
    if (result != ESP_OK) return result;
    ESP_LOGW("test_ota", "T7.06: eroare simulata dupa initializarea placii");
    return ESP_FAIL;
}
