#pragma once
#include "clock_types.h"

enum {
    TEST_ALL = 1, TEST_SEGMENTS, TEST_DIGITS, TEST_NUMBERS, TEST_SEPARATOR,
    TEST_BRIGHTNESS, TEST_BUZZER, TEST_BUTTONS, TEST_TEMPERATURE, TEST_LIGHT, TEST_I2C,
    TEST_RHYTHM_CLASSIC, TEST_RHYTHM_BELLS, TEST_RHYTHM_SUNRISE, TEST_RHYTHM_MARCH,
};

// Limita de timp și cadrul de test folosesc exclusiv timpul monoton.
int64_t hardware_test_duration(unsigned id);
bool hardware_test_frame(unsigned id, int64_t started, int64_t now, uint8_t separator_max,
                         output_frame_t *frame, unsigned *step);
