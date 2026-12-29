#pragma once

#include "clock_types.h"
#include <time.h>

typedef enum {
    CLOCK_PAGE_TIME,
    CLOCK_PAGE_DATE,
    CLOCK_PAGE_TEMPERATURE,
} clock_page_t;

typedef struct {
    uint32_t time_s, date_s, temperature_s;
} clock_durations_t;

typedef struct {
    output_frame_t frame;
    clock_durations_t durations;
    uint64_t cycle_start_us;
    clock_page_t page;
    bool manual, cycle_started, time_valid;
    uint16_t light_anchor;
    bool light_known;
    uint8_t separator_on;
    uint8_t temperature[4];  // Pagina pregătită separat de cadrul activ.
    bool alarm_active, alarm_snoozed, alarm_ringing;
    uint64_t alarm_ring_elapsed_us;
    bool pending;
} clock_core_t;

typedef struct {
    uint8_t digit_min, digit_max, separator_min, separator_max;
} brightness_limits_t;

extern const brightness_limits_t brightness_defaults;
bool clock_core_set_light(clock_core_t *core, uint16_t filtered, brightness_limits_t limits);

void clock_core_init(clock_core_t *core);

// O configurație validă reia ciclul automat la următorul pas. Modul manual se păstrează.
bool clock_core_set_durations(clock_core_t *core, clock_durations_t durations);
bool clock_core_select(clock_core_t *core, clock_page_t page);
void clock_core_auto(clock_core_t *core);

void clock_core_set_temperature(clock_core_t *core, bool valid, int16_t raw_sixteenths,
                                int16_t offset_tenths);

// local este ora locală validată sau NULL înainte de prima sincronizare.
void clock_core_step(clock_core_t *core, uint64_t elapsed_us, const struct tm *local,
                     bool online);
void clock_core_set_buzzer(clock_core_t *core, int64_t until_us);

// O citire fără modificări lasă destinația neatinsă.
bool clock_core_take_frame(clock_core_t *core, output_frame_t *frame);
