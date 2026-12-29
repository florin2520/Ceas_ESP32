// T2.04 cu U12 lipit. Simulăm absența numai la începutul tranzacției.
#include "board_wire.h"
#include "esp_log.h"

#ifdef SEPARATOR_TEST
esp_err_t simulated_reset(void);
void check_failure_interval(void);
#else
esp_err_t __real_board_wire_reset(void);
#endif

esp_err_t __wrap_board_wire_reset(void)
{
    static unsigned resets;
    // O singură secvență după pornire. Primele două resetări permit
    // conversia și citirea. După cele patru erori revenim definitiv la U12.
    if (resets < 7) {
        ++resets;
        if (resets >= 3 && resets <= 6) {
            ESP_LOGI("T2.04", "ABSENTA SIMULATA %u/4", resets - 2);
#ifdef SEPARATOR_TEST
            check_failure_interval();
#endif
            return ESP_ERR_NOT_FOUND;
        }
        if (resets == 7) ESP_LOGI("T2.04", "Reluare comunicare DS18B20");
    }
#ifdef SEPARATOR_TEST
    return simulated_reset();
#else
    return __real_board_wire_reset();
#endif
}
