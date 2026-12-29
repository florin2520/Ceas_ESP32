#include "hardware_test.h"
#include "alarm.h"
#include <string.h>

extern const uint8_t clock_digits[10];

int64_t hardware_test_duration(unsigned id)
{
    static const int64_t duration[] = {0, 5000000, 8000000, 4000000, 10000000,
        6000000, 16000000, 500000, 30000000, 15000000, 30000000, 15000000};
    if (id <= TEST_I2C) return duration[id];
    return alarm_rhythm_period_us(id - TEST_RHYTHM_CLASSIC);
}

bool hardware_test_frame(unsigned id, int64_t started, int64_t now, uint8_t separator_max,
                         output_frame_t *frame, unsigned *step)
{
    if (now < started || now - started >= hardware_test_duration(id)) return false;
    *step = (now - started) / 1000000;
    frame->buzzer_on = false;
    frame->buzzer_until_us = 0;
    if (id <= TEST_NUMBERS || id == TEST_BRIGHTNESS) frame->separator_pct = 0;
    switch (id) {
    case TEST_ALL:
        memset(frame->segments, 0xff, 4); break;
    case TEST_SEGMENTS:
        memset(frame->segments, 1U << *step, 4); break;
    case TEST_DIGITS:
        memset(frame->segments, 0, 4);
        frame->segments[*step] = 0xff; break;
    case TEST_NUMBERS:
        memset(frame->segments, clock_digits[*step], 4); break;
    case TEST_SEPARATOR:
        frame->separator_pct = *step % 2 == 0 ? separator_max : 0; break;
    case TEST_BRIGHTNESS:
        memset(frame->segments, 0xff, 4);
        frame->brightness = *step; break;
    case TEST_BUZZER:
        frame->buzzer_on = true;
        frame->buzzer_until_us = started + 500000; break;
    case TEST_RHYTHM_CLASSIC ... TEST_RHYTHM_MARCH:
        frame->buzzer_until_us = alarm_rhythm_until(id - TEST_RHYTHM_CLASSIC, started, now);
        frame->buzzer_on = frame->buzzer_until_us != 0;
        break;
    default: break;
    }
    return true;
}
