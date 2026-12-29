#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "clock_io.h"
#include "driver/ledc.h"

static unsigned duty, transitions;
#ifdef LIGHT_DEMO
#include "esp_timer.h"
#include <stdatomic.h>
extern atomic_uint light_tick_us;
static int64_t start_us;
#endif
esp_err_t __wrap_board_light_read(int *raw)
{
#ifdef LIGHT_DEMO
    unsigned second = atomic_load(&light_tick_us) / 1000000;
    *raw = second < 13 ? 363 : second < 20 ? 0 : second < 26 ? 4095 : 363;
#else
    *raw = 0;
#endif
    return ESP_OK;
}
static bool timer_ready, channel_ready;

esp_err_t __wrap_ledc_timer_config(const ledc_timer_config_t *cfg)
{
    assert(!timer_ready && cfg->freq_hz == 2000 && cfg->duty_resolution == LEDC_TIMER_10_BIT);
    assert(cfg->timer_num == LEDC_TIMER_0 && cfg->speed_mode == LEDC_LOW_SPEED_MODE);
    timer_ready = true;
    return ESP_OK;
}

esp_err_t __wrap_ledc_channel_config(const ledc_channel_config_t *cfg)
{
    assert(timer_ready && !channel_ready && cfg->gpio_num == 5 && !cfg->duty);
    assert(cfg->channel == LEDC_CHANNEL_0 && cfg->timer_sel == LEDC_TIMER_0);
    channel_ready = true;
    return ESP_OK;
}

static bool waiting_update;
static unsigned requested;

esp_err_t __wrap_ledc_set_duty(ledc_mode_t mode, ledc_channel_t channel, uint32_t value)
{
    assert(channel_ready && mode == LEDC_LOW_SPEED_MODE && channel == LEDC_CHANNEL_0);
    assert(!waiting_update);
#ifdef LIGHT_DEMO
    assert(value <= 512);
#else
    assert(value == (duty ? 0 : 20));
#endif
    requested = value;
    waiting_update = true;
    return ESP_OK;
}

esp_err_t __wrap_ledc_update_duty(ledc_mode_t mode, ledc_channel_t channel)
{
    assert(waiting_update && mode == LEDC_LOW_SPEED_MODE && channel == LEDC_CHANNEL_0);
    waiting_update = false;
    duty = requested;
    ++transitions;
    return ESP_OK;
}

#ifdef LIGHT_DEMO
void check_display(int64_t now_us, const clock_io_t *io)
{
    static unsigned seen;
    if (!start_us) start_us = now_us;
    // În timpul filtrării, cadrele ADC pot sosi chiar înainte de stingere.
    const unsigned tick = atomic_load(&light_tick_us);
    const int64_t delta = now_us - start_us - tick;
    assert(delta > -50000 && delta < 50000);
    const unsigned half = tick / 500000;
    const unsigned second = half / 2;
    const bool automatic = second >= 10 && second < 30;
    const output_frame_t *frame = &io->current;
    assert(channel_ready && !frame->buzzer_on);
    assert(!memcmp(frame->segments, (uint8_t[]){6, 0x5b, 0x4f, automatic ? 0x6d : 0x66}, 4));
    assert(duty == (frame->separator_pct * 1024U + 50) / 100);
    if (half % 2) {
        assert(!duty);
        return;
    }
    if (second < 1 || second > 30) return;
    unsigned expected = 0, level = 14;
    if (second < 5 || second == 30) expected = 2;
    else if (second < 10) expected = 50;
    else if (second < 13 || second >= 28) expected = 19;
    else if (second >= 15 && second < 20) {
        level = 0;
        expected = 2;
    } else if (second >= 22 && second < 26) {
        level = 15;
        expected = 50;
    }
    if (expected) {
        assert(frame->brightness == level && frame->separator_pct == expected);
        seen |= 1U << second;
    }
    if (second == 30) {
        for (unsigned i = 1; i <= 30; ++i) {
            if (i == 13 || i == 14 || i == 20 || i == 21 || i == 26 || i == 27) continue;
            assert(seen & (1U << i));
        }
        puts("SIM T2.06 OK");
    }
}
#elif defined(TEMPERATURE_DEMO)
#include "board_wire.h"
#include "esp_timer.h"

static unsigned attempt, index_byte;
static int64_t last_failure;

esp_err_t __wrap_board_wire_init(void) { return ESP_OK; }
bool __wrap_board_wire_ready(void) { return true; }
void __wrap_board_wire_write(uint8_t value) { }

void check_failure_interval(void)
{
    int64_t now = esp_timer_get_time();
    if (last_failure) {
        assert(now - last_failure >= 10000000 && now - last_failure < 10200000);
    }
    last_failure = now;
}

#ifdef TEMPERATURE_FAULT
esp_err_t simulated_reset(void)
#else
esp_err_t __wrap_board_wire_reset(void)
#endif
{
    ++attempt;
    index_byte = 0;
#ifndef TEMPERATURE_FAULT
    // Primele două resetări corespund conversiei și citirii inițiale.
    if (attempt >= 3 && attempt <= 6) {
        check_failure_interval();
        return ESP_ERR_NOT_FOUND;
    }
#endif
    return ESP_OK;
}

uint8_t __wrap_board_wire_read(void)
{
    static const uint8_t frames[][9] = {
        {0x91, 1, 75, 70, 127, 255, 12, 16, 112},
        {0x5e, 0xff, 75, 70, 127, 255, 12, 16, 106},
    };
    assert(index_byte < 9);
    return frames[attempt > 2][index_byte++];
}

void check_display(int64_t now_us, const clock_io_t *io)
{
    static int64_t start;
    static unsigned seen_time, seen_date, seen_temp;
    if (!start) start = now_us;
    unsigned second = (now_us - start + 50000) / 1000000;
    unsigned cycle = second / 10;
    unsigned phase = second % 10;
    const uint8_t *s = io->current.segments;
    assert(channel_ready && !io->current.buzzer_on);
    if (phase < 2) {
        assert(!memcmp(s, (uint8_t[]){0, 7, 0x3f, cycle < 2 ? 0x6d : 0x7d}, 4));
        seen_time |= 1U << cycle;
        return;
    }
    assert(!duty && !io->current.separator_pct);
    if (phase < 4) {
        assert(!memcmp(s, (uint8_t[]){0, 0x6d, 0x54, 0x77}, 4));
        seen_date |= 1U << cycle;
        return;
    }
    if (cycle == 0) {
        assert(!memcmp(s, (uint8_t[]){0x5b, 0x6d, 0x63, 0x39}, 4));
    } else if (cycle < 5) {
        assert(!memcmp(s, (uint8_t[]){0, 0x79, 0x50, 0x50}, 4));
    } else {
        assert(!memcmp(s, (uint8_t[]){0x40, 6, 0x3f, 0x39}, 4));
        if (seen_temp == 31) {
            assert(seen_time == 63 && seen_date == 63);
            puts("SIM T2.04 OK");
        }
    }
    seen_temp |= 1U << cycle;
}
#else
void check_display(int64_t now_us, const clock_io_t *io)
{
    static int64_t first;
    static unsigned step;
    if (!step) first = now_us;
    assert(channel_ready);
    const int64_t expected = step < 8 ? step * 250000 : 2000000 + (step - 8) * 500000;
    const int64_t delta = now_us - first - expected;
    assert(delta > -100000 && delta < 100000);
    if (step < 8 || step == 28) {
        uint8_t dots[4] = {0};
        dots[step % 4] = 0x80;
        assert(!duty && !memcmp(io->current.segments, dots, 4));
    } else {
        const uint8_t time[] = {0, 7, 0x3f, 0x6d};
        assert(!memcmp(io->current.segments, time, 4));
        assert(duty == (step % 2 ? 0 : 20));
    }
    if (++step == 29) {
        assert(transitions == 20);
        puts("SIM T1.09 OK");
        step = 1;
        first = now_us;
        transitions = 0;
    }
}
#endif
