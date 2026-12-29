#pragma once
#include "clock_core.h"

typedef enum {
    BUTTON_NONE, BUTTON_MANUAL, BUTTON_AUTO, BUTTON_WIFI, BUTTON_MENU,
    BUTTON_NEXT, BUTTON_INCREMENT, BUTTON_SAVE, BUTTON_ALARM_SNOOZE, BUTTON_ALARM_STOP,
} button_event_t;

typedef enum { BUTTON_NORMAL, BUTTON_NUMBER, BUTTON_SWITCH, BUTTON_ALARM, BUTTON_TEST, BUTTON_OTA, BUTTON_RESET } button_mode_t;

typedef struct {
    uint64_t changed_us, pressed_us, repeat_us;
    unsigned candidate, stable;
    button_mode_t mode;
    bool consumed, repeated;
} buttons_t;

// Starea inițială este zero. Un bit activ reprezintă un contact apăsat.
button_event_t buttons_poll(buttons_t *keys, uint64_t now_us, bool sw1, bool sw2,
                            button_mode_t mode);
void buttons_apply_page(clock_core_t *core, button_event_t event);
