// T3.07 folosește o oră simulată, butoanele și stocarea normale.
#include "clock_core.h"
#include "esp_log.h"

void __real_clock_core_step(clock_core_t *, uint64_t, const struct tm *, bool);

void __wrap_clock_core_step(clock_core_t *core, uint64_t elapsed_us,
                            const struct tm *local, bool online)
{
    static bool started;
    if (!started) {
        ESP_LOGI("T3.07", "PROBA T3.07 - ora simulata, NVS activ");
        started = true;
    }
    const unsigned seconds = (12 * 3600 + 34 * 60 + elapsed_us / 1000000) % 86400;
    const struct tm sample = {
        .tm_hour = seconds / 3600,
        .tm_min = seconds / 60 % 60,
        .tm_sec = seconds % 60,
        .tm_mday = 18,
        .tm_mon = 11,
        .tm_year = 126,
    };
    __real_clock_core_step(core, elapsed_us, &sample, true);
}
