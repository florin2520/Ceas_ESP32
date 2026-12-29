#include "alarm.h"

enum { RING_US = 60000000, SNOOZE_US = 300000000 };

// BZ1 este activ. Duratele în ms alternează sunet și pauză, începând cu sunet.
static const uint16_t patterns[][16] = {
    {500, 500},                                // Clasic
    // Trei bipuri: două grupuri de câte trei bipuri, apoi un accent scurt și unul lung.
    {160, 160, 160, 160, 320, 320,
     160, 160, 160, 160, 320, 320,
     160, 160, 640, 480},
    {100, 500, 200, 400, 300, 300, 500, 700}, // Răsărit
    {320, 160, 160, 160, 320, 160, 160, 560}, // Marș
};

bool alarm_configure(alarm_t *a, const settings_t *s, alarm_occurrence_t last)
{
    bool changed = !a->configured || !settings_same_alarm(&a->program, s);
    bool first = !a->configured;
    a->program = *s;
    a->configured = true;
    if (!changed) return false;
    a->last = last;
    a->ring_started_us = a->snooze_until_us = 0;
    a->state = s->value[14] ? ALARM_ARMED : ALARM_OFF;
    // O alarmă unică deja semnalată nu se mai armează după întreruperea alimentării.
    if (first && s->value[14] == 1 && last.day) {
        a->state = ALARM_OFF;
        return true;
    }
    return false;
}

static bool eligible(const settings_t *s, const struct tm *local)
{
    if (!local || local->tm_hour != s->value[12] || local->tm_min != s->value[13] ||
        local->tm_wday < 0 || local->tm_wday > 6 ||
        local->tm_year < 0 || local->tm_year > 300 || local->tm_yday < 0 || local->tm_yday > 365)
        return false;
    unsigned day = local->tm_wday;
    switch (s->value[14]) {
    case 1:
    case 2:
        return true;
    case 3:
        return day >= 1 && day <= 5;
    case 4:
        return day == 0 || day == 6;
    case 5:
        return s->value[day ? 14 + day : 21] != 0;
    default:
        return false;
    }
}

static unsigned finish(alarm_t *a)
{
    a->state = a->program.value[14] == 1 ? ALARM_OFF : ALARM_ARMED;
    a->ring_started_us = a->snooze_until_us = 0;
    return a->state == ALARM_OFF ? ALARM_EVENT_DISABLE : ALARM_EVENT_NONE;
}

unsigned alarm_update(alarm_t *a, uint64_t now, const struct tm *local,
                      alarm_command_t command)
{
    if (a->state == ALARM_OFF) return ALARM_EVENT_NONE;
    if (a->state == ALARM_RINGING) {
        if (now - a->ring_started_us >= RING_US || command == ALARM_COMMAND_STOP)
            return finish(a);
        if (command == ALARM_COMMAND_SNOOZE) {
            a->state = ALARM_SNOOZED;
            a->snooze_until_us = now + SNOOZE_US;
        }
        return ALARM_EVENT_NONE;
    }
    if (a->state == ALARM_SNOOZED) {
        if (now >= a->snooze_until_us) {
            a->state = ALARM_RINGING;
            a->ring_started_us = now;
        }
        return ALARM_EVENT_NONE;
    }
    if (!eligible(&a->program, local)) return ALARM_EVENT_NONE;
    alarm_occurrence_t key = {
        .day = (uint32_t)(local->tm_year + 1900) * 512 + local->tm_yday,
        .minute = local->tm_hour * 60 + local->tm_min,
    };
    // Aceeași apariție locală sau o dată anterioară după o corecție a orei.
    if (key.day < a->last.day ||
        (key.day == a->last.day && key.minute == a->last.minute))
        return ALARM_EVENT_NONE;
    a->last = key;
    a->state = ALARM_RINGING;
    a->ring_started_us = now;
    return ALARM_EVENT_OCCURRENCE;
}

int64_t alarm_sound_until(const alarm_t *a, uint64_t now)
{
    if (a->state != ALARM_RINGING) return 0;
    return alarm_rhythm_until(a->program.value[22], a->ring_started_us, now);
}

unsigned alarm_rhythm_period_us(unsigned rhythm)
{
    if (rhythm >= sizeof(patterns) / sizeof(patterns[0])) return 0;
    unsigned period_ms = 0;
    const unsigned count = sizeof(patterns[0]) / sizeof(patterns[0][0]);
    for (unsigned i = 0; i < count; ++i) period_ms += patterns[rhythm][i];
    return period_ms * 1000;
}

int64_t alarm_rhythm_until(unsigned rhythm, uint64_t started, uint64_t now)
{
    if (now < started || now - started >= RING_US) return 0;
    unsigned period_us = alarm_rhythm_period_us(rhythm);
    if (!period_us) return 0;
    const uint16_t *steps = patterns[rhythm];
    const unsigned count = sizeof(patterns[0]) / sizeof(patterns[0][0]);
    uint64_t age = now - started;
    unsigned phase_us = age % period_us;
    for (unsigned i = 0; i < count; ++i) {
        unsigned duration_us = steps[i] * 1000;
        if (phase_us < duration_us) {
            if (i % 2) return 0;
            uint64_t end = age + duration_us - phase_us;
            return started + (end < RING_US ? end : RING_US);
        }
        phase_us -= duration_us;
    }
    return 0;
}
