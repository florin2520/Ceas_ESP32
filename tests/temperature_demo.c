// T2.04 folosește timpul simulat doar pentru paginile de oră și dată.
#include "clock_core.h"
#include "esp_log.h"

void __real_clock_core_step(clock_core_t *, uint64_t, const struct tm *, bool);

void __wrap_clock_core_step(clock_core_t *core, uint64_t elapsed_us, const struct tm *local,
                            bool online)
{
    const uint64_t seconds = elapsed_us / 1000000;
    static bool announced;
    if (!announced) {
        ESP_LOGI("T2.04", "PROBA T2.04 ora si data simulate, DS18B20 pe GPIO3");
        clock_core_set_durations(core, (clock_durations_t){2, 2, 6});
        announced = true;
    }
    const unsigned minutes = (7 * 60 + 5 + (seconds + 45) / 60) % 1440;
    const struct tm sample = {
        .tm_hour = minutes / 60, .tm_min = minutes % 60,
        .tm_mday = 5, .tm_mon = 2,
    };
    __real_clock_core_step(core, elapsed_us, &sample, true);
}
