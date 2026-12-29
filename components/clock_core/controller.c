#include "clock_core.h"
#include <string.h>

const uint8_t clock_digits[10] = {0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f};

// IA FE MA AP MY IU JL AU SE OC NO DE. M este aproximat prin n ca în atelier.
static const uint8_t months[12][2] = {
    {0x06, 0x77}, {0x71, 0x79}, {0x54, 0x77}, {0x77, 0x73},
    {0x54, 0x6e}, {0x06, 0x3e}, {0x1e, 0x38}, {0x77, 0x3e},
    {0x6d, 0x79}, {0x3f, 0x39}, {0x54, 0x3f}, {0x5e, 0x79},
};

static void leading_pair(uint8_t *segments, unsigned value)
{
    segments[0] = value < 10 ? 0 : clock_digits[value / 10];
    segments[1] = clock_digits[value % 10];
}

void clock_core_set_temperature(clock_core_t *core, bool valid, int16_t raw_sixteenths,
                                int16_t offset_tenths)
{
    enum { MINUS = 0x40, DEGREE = 0x63, CELSIUS = 0x39 };
    // O unitate reprezintă 1/80 °C. Ambele intrări sunt astfel exacte.
    const int32_t corrected = raw_sixteenths * 5 + offset_tenths * 8;
    const int value = (corrected + (corrected < 0 ? -40 : 40)) / 80;
    uint8_t *out = core->temperature;
    if (!valid || value < -99 || value > 999) {
        memcpy(out, (const uint8_t[]){0, 0x79, 0x50, 0x50}, 4); // Err
    } else if (value >= 100) {
        out[0] = clock_digits[value / 100];
        out[1] = clock_digits[value / 10 % 10];
        out[2] = clock_digits[value % 10];
        out[3] = DEGREE;
    } else if (value <= -10) {
        out[0] = MINUS;
        leading_pair(out + 1, -value);
        out[3] = CELSIUS;
    } else {
        leading_pair(out, value < 0 ? -value : value);
        if (value < 0) out[0] = MINUS;
        out[2] = DEGREE;
        out[3] = CELSIUS;
    }
}

void clock_core_init(clock_core_t *core)
{
    *core = (clock_core_t){
        .separator_on = brightness_defaults.separator_min,
        .durations = {.time_s = 20, .date_s = 5, .temperature_s = 5},
    };
    clock_core_set_temperature(core, false, 0, 0);
}

bool clock_core_set_durations(clock_core_t *core, clock_durations_t durations)
{
    if (!durations.time_s || !durations.date_s || !durations.temperature_s) return false;
    if (core->durations.time_s != durations.time_s ||
        core->durations.date_s != durations.date_s ||
        core->durations.temperature_s != durations.temperature_s) {
        core->durations = durations;
        core->cycle_started = false;
    }
    return true;
}

bool clock_core_select(clock_core_t *core, clock_page_t page)
{
    if ((unsigned)page > CLOCK_PAGE_TEMPERATURE) return false;
    core->manual = true;
    core->page = page;
    return true;
}

void clock_core_auto(clock_core_t *core)
{
    core->manual = false;
    core->cycle_started = false;
    core->page = CLOCK_PAGE_TIME;
}

static void advance_cycle(clock_core_t *core, uint64_t now_us)
{
    if (core->manual) return;
    if (!core->cycle_started || now_us < core->cycle_start_us) {
        core->cycle_start_us = now_us;
        core->cycle_started = true;
    }
    const uint64_t time_end = core->durations.time_s;
    const uint64_t date_end = time_end + core->durations.date_s;
    const uint64_t period = date_end + core->durations.temperature_s;
    // Plecăm de la prima oră validă. Întârzierile nu deplasează ciclurile viitoare.
    const uint64_t second = ((now_us - core->cycle_start_us) / 1000000) % period;
    core->page = second < time_end ? CLOCK_PAGE_TIME :
                 second < date_end ? CLOCK_PAGE_DATE : CLOCK_PAGE_TEMPERATURE;
}

void clock_core_step(clock_core_t *core, uint64_t elapsed_us, const struct tm *local,
                     bool online)
{
    uint8_t segments[4] = {0};
    uint8_t separator = 0;
    const bool phase = (elapsed_us / 500000) % 2 == 0;
    core->time_valid = local != NULL;
    if (local) {
        if (!core->alarm_ringing) advance_cycle(core, elapsed_us);
    }
    else clock_core_auto(core);
    const clock_page_t page = core->alarm_ringing ? CLOCK_PAGE_TIME : core->page;
    if (local && page == CLOCK_PAGE_TEMPERATURE) {
        memcpy(segments, core->temperature, sizeof(segments));
    } else if (local && page == CLOCK_PAGE_DATE && (unsigned)local->tm_mon < 12 &&
        local->tm_mday >= 1 && local->tm_mday <= 31) {
        leading_pair(segments, local->tm_mday);
        memcpy(segments + 2, months[local->tm_mon], 2);
    } else if (local && page == CLOCK_PAGE_TIME && (unsigned)local->tm_hour < 24 &&
               (unsigned)local->tm_min < 60) {
        leading_pair(segments, local->tm_hour);
        segments[2] = clock_digits[local->tm_min / 10];
        segments[3] = clock_digits[local->tm_min % 10];
        if (core->alarm_ringing &&
            ((elapsed_us - core->alarm_ring_elapsed_us) / 250000) % 2)
            memset(segments, 0, sizeof(segments));
        if (core->alarm_active && (!core->alarm_snoozed || (elapsed_us / 250000) % 2 == 0))
            segments[3] |= 0x80;
        if (phase && online) separator = core->separator_on;
    } else {
        // Faza absolută evită acumularea întârzierilor de planificare.
        segments[(elapsed_us / 250000) % 4] = 0x80;
        online = true; // Animația are întotdeauna exact un punct.
    }
    if (!online && phase) segments[1] |= 0x80;

    if (memcmp(core->frame.segments, segments, sizeof(segments)) != 0 ||
        core->frame.separator_pct != separator) {
        memcpy(core->frame.segments, segments, sizeof(segments));
        core->frame.separator_pct = separator;
        core->pending = true;
    }
}

void clock_core_set_buzzer(clock_core_t *core, int64_t until_us)
{
    const bool on = until_us > 0;
    if (core->frame.buzzer_on != on || core->frame.buzzer_until_us != until_us) {
        core->frame.buzzer_on = on;
        core->frame.buzzer_until_us = until_us;
        core->pending = true;
    }
}

bool clock_core_take_frame(clock_core_t *core, output_frame_t *frame)
{
    if (!core->pending) {
        return false;
    }

    *frame = core->frame;
    core->pending = false;
    return true;
}
