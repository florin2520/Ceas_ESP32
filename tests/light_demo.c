// T2.06 schimbă doar calibrarea separatorului. Cifrele urmăresc mereu R22.
#include "clock_core.h"
#include "esp_log.h"

void __real_clock_core_step(clock_core_t *, uint64_t, const struct tm *, bool);
bool __real_clock_core_set_light(clock_core_t *, uint16_t, brightness_limits_t);

static unsigned phase;
static uint16_t last_light;
#ifdef SEPARATOR_TEST
#include <stdatomic.h>
atomic_uint light_tick_us;
#endif

bool __wrap_clock_core_set_light(clock_core_t *core, uint16_t filtered, brightness_limits_t limits)
{
    last_light = filtered;
    if (phase < 2) {
        limits.separator_min = limits.separator_max = phase ? brightness_defaults.separator_max : brightness_defaults.separator_min;
    }
    return __real_clock_core_set_light(core, filtered, limits);
}

void __wrap_clock_core_step(clock_core_t *core, uint64_t elapsed_us, const struct tm *local,
                            bool online)
{
#ifdef SEPARATOR_TEST
    atomic_store(&light_tick_us, (unsigned)elapsed_us);
#endif
    const unsigned second = elapsed_us / 1000000 % 30;
    const unsigned next = second < 5 ? 0 : second < 10 ? 1 : 2;
    static bool started;
    if (!started || phase != next) {
        phase = next;
        started = true;
        ESP_LOGI("T2.06", "PROBA T2.06 %s",
                 phase == 0 ? "2%" : phase == 1 ? "50%" : "automat");
        if (core->light_known) {
            __wrap_clock_core_set_light(core, last_light, brightness_defaults);
        }
    }
    const struct tm sample = {.tm_hour = 12, .tm_min = phase == 2 ? 35 : 34};
    clock_core_select(core, CLOCK_PAGE_TIME);
    __real_clock_core_step(core, elapsed_us, &sample, true);
}
