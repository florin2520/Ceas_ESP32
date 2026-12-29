// PWM este comandat de io_task și în imaginile de probă.
#include "clock_core.h"
#include "clock_io.h"
#include "esp_log.h"

#if !defined(TEMPERATURE_DEMO) && !defined(LIGHT_DEMO)
void __real_clock_core_step(clock_core_t *, uint64_t, const struct tm *, bool);

void __wrap_clock_core_step(clock_core_t *core, uint64_t elapsed_us, const struct tm *local,
                            bool online)
{
    static const struct tm sample = {.tm_hour = 7, .tm_min = 5};
    const uint64_t phase = elapsed_us % 12000000;
    const bool valid = phase >= 2000000;
    static int previous = -1;
    if (previous != valid) {
        ESP_LOGI("T1.09", "PROBA T1.09 %s", valid ? "7:05 (10 s)" : "U1-U4 (2 s)");
        previous = valid;
    }
    __real_clock_core_step(core, phase, valid ? &sample : NULL, valid);
}

#endif

#ifdef SEPARATOR_TEST
void check_display(int64_t, const clock_io_t *);
void __wrap_clock_io_poll_display(int64_t now_us, const clock_io_t *io)
{
    check_display(now_us, io);
}
#endif
