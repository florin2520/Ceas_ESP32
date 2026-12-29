#include <assert.h>
#include <stdio.h>
#include "clock_core.h"
#include "sensors.h"
#include "board_light.h"

static int input;
static bool failure;

void __wrap_clock_io_separator(uint8_t pct)
{
    assert(pct <= 100);
}

esp_err_t __wrap_board_light_read(int *raw)
{
    *raw = input;
    return failure ? ESP_ERR_TIMEOUT : ESP_OK;
}

void check_light(void)
{
    light_state_t filter = {0};
    light_sample_t sample;
    for (unsigned i = 0; i < 10; ++i) {
        input = i * 100;
        assert(light_poll(&filter, i * 100000, &sample));
        assert(sample.error == ESP_OK && sample.filtered == i * 50);
        assert(!light_poll(&filter, i * 100000 + 99999, &sample));
    }
    input = 1000;
    assert(light_poll(&filter, 1000000, &sample) && sample.filtered == 550);
    failure = true;
    assert(light_poll(&filter, 1100000, &sample) && sample.error == ESP_ERR_TIMEOUT);
    failure = false;
    input = 0;
    assert(light_poll(&filter, 1200000, &sample) && !sample.filtered);

    clock_core_t core;
    clock_core_init(&core);
    const struct tm t = {.tm_hour = 12};
    brightness_limits_t limits = brightness_defaults;
    unsigned previous = 0, pwm = 2;
    for (unsigned x = 0; x <= 4095; ++x) {
        assert(clock_core_set_light(&core, x, limits));
        clock_core_step(&core, 0, &t, true);
        assert(core.frame.brightness >= previous && core.frame.brightness <= 15);
        assert(core.frame.separator_pct >= pwm && core.frame.separator_pct <= 50);
        previous = core.frame.brightness;
        pwm = core.frame.separator_pct;
    }
    assert(previous == 15 && pwm == 50);
    assert(clock_core_set_light(&core, 164, limits));
    assert(core.frame.brightness == 3 && core.separator_on == 4);
    assert(clock_core_set_light(&core, 363, limits));
    assert(core.frame.brightness == 14 && core.separator_on == 19);
    assert(clock_core_set_light(&core, 364, limits));
    assert(core.light_anchor == 363);
    assert(clock_core_set_light(&core, 2048, limits));
    assert(core.frame.brightness == 15 && core.separator_on == 32);
    assert(clock_core_set_light(&core, 2047, limits));
    assert(core.frame.brightness == 15);
    limits.separator_min = limits.separator_max = 70;
    assert(clock_core_set_light(&core, 2048, limits));
    clock_core_step(&core, 0, &t, true);
    assert(core.frame.brightness == 15 && core.frame.separator_pct == 70);
    clock_core_step(&core, 500000, &t, true);
    assert(!core.frame.separator_pct);
    clock_core_step(&core, 0, &t, false);
    assert(!core.frame.separator_pct);
    clock_core_step(&core, 0, NULL, false);
    assert(!core.frame.separator_pct && core.frame.brightness == 15);
    limits.separator_min = 71;
    assert(!clock_core_set_light(&core, 0, limits));
    assert(core.frame.brightness == 15 && core.separator_on == 70);
    assert(clock_core_set_light(&core, 0, brightness_defaults));
    assert(!core.frame.brightness && core.separator_on == 2);
    puts("SIM T2.05 OK");
}
