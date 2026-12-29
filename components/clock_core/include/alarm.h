#pragma once
#include "clock_core.h"
#include "settings.h"

typedef enum {
    ALARM_OFF, ALARM_ARMED, ALARM_RINGING, ALARM_SNOOZED,
} alarm_state_t;

typedef enum {
    ALARM_COMMAND_NONE, ALARM_COMMAND_SNOOZE, ALARM_COMMAND_STOP,
} alarm_command_t;

enum {
    ALARM_EVENT_NONE = 0,
    ALARM_EVENT_OCCURRENCE = 1,
    ALARM_EVENT_DISABLE = 2,
};

typedef struct {
    alarm_state_t state;
    settings_t program;
    alarm_occurrence_t last;
    bool configured;
    uint64_t ring_started_us, snooze_until_us;
} alarm_t;

// True dacă un mod unic deja declanșat trebuie dezactivat după repornire.
bool alarm_configure(alarm_t *alarm, const settings_t *settings, alarm_occurrence_t last);
unsigned alarm_update(alarm_t *alarm, uint64_t now, const struct tm *local,
                      alarm_command_t command);
int64_t alarm_sound_until(const alarm_t *alarm, uint64_t now);
unsigned alarm_rhythm_period_us(unsigned rhythm);
int64_t alarm_rhythm_until(unsigned rhythm, uint64_t started, uint64_t now);
