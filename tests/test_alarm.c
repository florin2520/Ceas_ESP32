#include <assert.h>
#include <stdio.h>
#include "alarm.h"
#include "buttons.h"
#include "nvs.h"

static void check_week(void)
{
    for (unsigned mode = 0; mode <= 5; ++mode) {
        settings_t s;
        settings_defaults(&s);
        s.value[14] = mode;
        for (unsigned p = 15; p <= 21; ++p) s.value[p] = p == 16 || p == 18;
        alarm_t a = {0};
        assert(!alarm_configure(&a, &s, (alarm_occurrence_t){0}));
        assert(!alarm_update(&a, 0, NULL, ALARM_COMMAND_NONE));
        for (unsigned d = 0; d < 7; ++d) {
            struct tm local = {.tm_year = 126, .tm_yday = 347 + d, .tm_wday = (d + 1) % 7,
                               .tm_hour = s.value[12], .tm_min = s.value[13]};
            uint64_t now = (d + 1) * 86400000000ULL;
            bool due = mode == 2 || (mode == 1 && d == 0) || (mode == 3 && d < 5) ||
                       (mode == 4 && d >= 5) || (mode == 5 && (d == 1 || d == 3));
            assert(alarm_update(&a, now, &local, ALARM_COMMAND_NONE) == (due ? ALARM_EVENT_OCCURRENCE : 0));
            if (due) {
                assert(alarm_sound_until(&a, now) == now + 500000);
                assert(!alarm_sound_until(&a, now + 500000));
                assert(alarm_update(&a, now + 1000000, &local, ALARM_COMMAND_STOP) ==
                       (mode == 1 ? ALARM_EVENT_DISABLE : 0));
                local.tm_isdst = 1;
                assert(!alarm_update(&a, now + 2000000, &local, ALARM_COMMAND_NONE));
            }
        }
    }
}

static void check_snooze(void)
{
    settings_t s;
    settings_defaults(&s);
    s.value[12] = 23; s.value[13] = 59; s.value[14] = 1;
    alarm_t a = {0};
    struct tm local = {.tm_year = 126, .tm_yday = 364, .tm_wday = 4, .tm_hour = 23, .tm_min = 59};
    assert(!alarm_configure(&a, &s, (alarm_occurrence_t){0}));
    assert(alarm_update(&a, 1000000, &local, ALARM_COMMAND_NONE) == ALARM_EVENT_OCCURRENCE);
    assert(!alarm_update(&a, 2000000, &local, ALARM_COMMAND_SNOOZE));
    assert(a.state == ALARM_SNOOZED && !alarm_sound_until(&a, 2000000));
    local.tm_year++; local.tm_yday = 0; local.tm_wday++; local.tm_hour = 0; local.tm_min = 4;
    assert(!alarm_update(&a, 301999999, &local, ALARM_COMMAND_NONE));
    assert(a.state == ALARM_SNOOZED);
    assert(!alarm_update(&a, 302000000, &local, ALARM_COMMAND_NONE));
    assert(a.state == ALARM_RINGING);
    assert(alarm_update(&a, 362000000, &local, ALARM_COMMAND_NONE) == ALARM_EVENT_DISABLE);
    assert(a.state == ALARM_OFF);
}

static void check_storage(void)
{
    const char *name = "test_alarm_v1";
    settings_store_t store;
    assert(settings_store_load(&store, name) == ESP_OK);
    struct { uint32_t schema, revision; int16_t value[22]; } old = {.schema = 1, .revision = 8};
    for (unsigned i = 0; i < 22; ++i) old.value[i] = store.active.value[i];
    old.value[14] = 1;
    nvs_handle_t handle;
    assert(nvs_open(name, NVS_READWRITE, &handle) == ESP_OK);
    assert(nvs_set_blob(handle, "config", &old, sizeof(old)) == ESP_OK);
    assert(nvs_commit(handle) == ESP_OK);
    nvs_close(handle);
    assert(settings_store_load(&store, name) == ESP_OK);
    assert(store.active.revision == 8 && store.active.value[14] == 1 && !store.last_alarm.day);
    alarm_occurrence_t occurrence = {.day = 2026 * 512 + 350, .minute = 420};
    assert(settings_store_mark_alarm(&store, name, &store.active, occurrence) == ESP_OK);
    settings_t draft = store.active;
    draft.value[10] = 1;
    draft.value[22] = 2;
    assert(settings_store_save(&store, name, &draft) == ESP_OK);
    assert(settings_store_load(&store, name) == ESP_OK);
    assert(store.last_alarm.day == occurrence.day && store.active.value[10] == 1);
    assert(store.active.value[22] == 2);
    alarm_t a = {0};
    assert(alarm_configure(&a, &store.active, store.last_alarm) && a.state == ALARM_OFF);
    assert(settings_store_disable_alarm(&store, name, &store.active) == ESP_OK);
    assert(settings_store_load(&store, name) == ESP_OK);
    assert(!store.active.value[14] && !store.last_alarm.day);
    draft = store.active; draft.value[14] = 2;
    assert(settings_store_save(&store, name, &draft) == ESP_OK);
    assert(settings_store_mark_alarm(&store, name, &store.active, occurrence) == ESP_OK);
    draft = store.active; draft.value[13] = (draft.value[13] + 1) % 60;
    assert(settings_store_save(&store, name, &draft) == ESP_OK);
    assert(!store.last_alarm.day);
}

static void check_web_settings(void)
{
    settings_t s;
    assert(settings_decode(&s, "8,20,5,5,-12,0,15,2,50,30,1,0,7,30,5,1,0,0,0,0,0,0,3"));
    assert(s.value[22] == 3);
    assert(!settings_decode(&s, "8,20,5,5,-12,0,15,2,50,30,1,0,7,30,5,1,0,0,0,0,0,0,4"));
    assert(!settings_decode(&s, "8,20,5,5,-12,0,15,2,50,30,1,0,7,30,5,0,0,0,0,0,0,0,1"));
    assert(s.revision == 8 && s.value[4] == -12 && s.value[15] == 1);
    assert(!settings_decode(&s, "4294967296,20,5,5,-12,0,15,2,50,30,1,0,7,30,5,1,0,0,0,0,0,0,0"));
    assert(!settings_decode(&s, "8,20,0,5,-12,0,15,2,50,30,1,0,7,30,5,1,0,0,0,0,0,0,0"));
    assert(!settings_decode(&s, "8,20,5,5,-12,15,0,2,50,30,1,0,7,30,5,1,0,0,0,0,0,0,0"));
    assert(!settings_decode(&s, "8,20,5,5,-12,0,15,2,50,30,1,1,7,30,5,1,0,0,0,0,0,0,0"));
    assert(!settings_decode(&s, "8,20,5,5,-12,0,15,2,50,30,1,0,7,30,5,1,0,0,0,0,0,0,1,0"));
    assert(!settings_decode(&s, "8,20,5,5,-12,0,15,2,50,30,1,0,7,30,5,1,0,0,0,0,0"));
    puts("SIM T6.01 INPUT OK");
}

static void check_reprogram(void)
{
    settings_t s;
    settings_defaults(&s);
    s.value[12] = 3; s.value[13] = 30; s.value[14] = 2;
    alarm_t a = {0};
    struct tm local = {.tm_year = 126, .tm_yday = 87, .tm_wday = 0, .tm_hour = 2, .tm_min = 59};
    assert(!alarm_configure(&a, &s, (alarm_occurrence_t){0}));
    assert(!alarm_update(&a, 1000000, &local, ALARM_COMMAND_NONE));
    local.tm_hour = 4; local.tm_min = 0;
    assert(!alarm_update(&a, 2000000, &local, ALARM_COMMAND_NONE));
    s.value[12] = 4;
    assert(!alarm_configure(&a, &s, (alarm_occurrence_t){0}));
    local.tm_min = 30;
    assert(alarm_update(&a, 3000000, &local, ALARM_COMMAND_NONE) == ALARM_EVENT_OCCURRENCE);
    assert(!alarm_update(&a, 4000000, &local, ALARM_COMMAND_STOP));
    s.value[10] = 1;
    assert(!alarm_configure(&a, &s, a.last));
    assert(!alarm_update(&a, 5000000, &local, ALARM_COMMAND_NONE));
    local.tm_yday--;
    assert(!alarm_update(&a, 6000000, &local, ALARM_COMMAND_NONE));
}

static void check_display_and_buttons(void)
{
    clock_core_t core;
    clock_core_init(&core);
    struct tm local = {.tm_hour = 12, .tm_min = 34};
    clock_core_step(&core, 0, &local, true);
    assert(!(core.frame.segments[3] & 0x80));
    core.alarm_active = true;
    clock_core_step(&core, 100000, &local, true);
    assert(core.frame.segments[3] & 0x80);
    core.alarm_snoozed = true;
    clock_core_step(&core, 250000, &local, false);
    assert(!(core.frame.segments[3] & 0x80) && (core.frame.segments[1] & 0x80));
    core.alarm_snoozed = false;
    core.alarm_ringing = true;
    core.alarm_ring_elapsed_us = 1000000;
    clock_core_step(&core, 1000000, &local, true);
    assert(core.frame.segments[0] == 6);
    clock_core_step(&core, 1250000, &local, true);
    assert(!(core.frame.segments[0] | core.frame.segments[1] | core.frame.segments[2]));
    assert(core.frame.segments[3] == 0x80);
    buttons_t keys = {0};
    assert(!buttons_poll(&keys, 0, false, false, BUTTON_ALARM));
    assert(!buttons_poll(&keys, 100000, true, false, BUTTON_ALARM));
    assert(!buttons_poll(&keys, 130000, true, false, BUTTON_ALARM));
    assert(!buttons_poll(&keys, 200000, false, false, BUTTON_ALARM));
    assert(buttons_poll(&keys, 230000, false, false, BUTTON_ALARM) == BUTTON_ALARM_SNOOZE);
    assert(!buttons_poll(&keys, 300000, false, true, BUTTON_ALARM));
    assert(!buttons_poll(&keys, 330000, false, true, BUTTON_ALARM));
    assert(!buttons_poll(&keys, 400000, false, false, BUTTON_ALARM));
    assert(buttons_poll(&keys, 430000, false, false, BUTTON_ALARM) == BUTTON_ALARM_STOP);
}

static void check_rhythms(void)
{
    const unsigned first_ms[] = {500, 160, 100, 320};
    const unsigned periods_ms[] = {1000, 4000, 3000, 2000};
    alarm_t a = {.state = ALARM_RINGING, .ring_started_us = 1000000};
    for (unsigned i = 0; i < 4; ++i) {
        a.program.value[22] = i;
        uint64_t end = a.ring_started_us + first_ms[i] * 1000;
        assert(alarm_sound_until(&a, end - 1) == end);
        assert(!alarm_sound_until(&a, end));
        uint64_t next = a.ring_started_us + periods_ms[i] * 1000;
        assert(alarm_sound_until(&a, next) == next + first_ms[i] * 1000);
        assert(!alarm_sound_until(&a, a.ring_started_us + 60000000));
    }
    a.program.value[22] = 1;
    const unsigned starts_ms[] = {0, 320, 640, 1280, 1600, 1920, 2560, 2880};
    const unsigned ends_ms[] = {160, 480, 960, 1440, 1760, 2240, 2720, 3520};
    for (unsigned i = 0; i < 8; ++i) {
        uint64_t start = a.ring_started_us + starts_ms[i] * 1000;
        uint64_t end = a.ring_started_us + ends_ms[i] * 1000;
        assert(alarm_sound_until(&a, start) == end);
        assert(alarm_sound_until(&a, end - 1) == end);
        assert(!alarm_sound_until(&a, end));
        assert(!alarm_sound_until(&a, start + 4000000 - 1));
    }
}

void check_alarm(void)
{
    check_rhythms();
    check_week();
    check_snooze();
    check_storage();
    check_reprogram();
    check_display_and_buttons();
    check_web_settings();
    puts("SIM T5.04 OK");
}
