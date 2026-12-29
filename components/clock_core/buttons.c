#include "buttons.h"

enum { SW1 = 1, SW2 = 2, BOTH = 3, FILTER_US = 30000 };

button_event_t buttons_poll(buttons_t *keys, uint64_t now, bool sw1, bool sw2,
                            button_mode_t mode)
{
    const unsigned raw = (sw1 ? SW1 : 0) | (sw2 ? SW2 : 0);
    if (raw != keys->candidate) {
        keys->candidate = raw;
        keys->changed_us = now;
    }
    // O comandă începută pe alt ecran nu se propagă la schimbarea modului.
    if (keys->stable && keys->mode != mode) keys->consumed = true;
    if (raw != keys->stable) {
        // Suspendăm și repetarea cât timp eliberarea este în curs de validare.
        if (now - keys->changed_us < FILTER_US) return BUTTON_NONE;
        const unsigned old = keys->stable;
        keys->stable = raw;
        if (!raw) {
            const bool short_press = !keys->consumed && !keys->repeated;
            keys->consumed = keys->repeated = false;
            if (!short_press || old == BOTH) return BUTTON_NONE;
            if (mode == BUTTON_TEST || mode == BUTTON_OTA) return BUTTON_NONE;
            if (mode == BUTTON_NORMAL) return old == SW1 ? BUTTON_MANUAL : BUTTON_AUTO;
            if (mode == BUTTON_ALARM) return old == SW1 ? BUTTON_ALARM_SNOOZE : BUTTON_ALARM_STOP;
            return old == SW1 ? BUTTON_NEXT : BUTTON_INCREMENT;
        }
        if (old && (raw != BOTH || keys->repeated || mode != BUTTON_NORMAL)) {
            keys->consumed = true;
        }
        keys->pressed_us = now;
        keys->mode = mode;
        keys->repeat_us = 500000;
    }
    if (!raw || keys->consumed) return BUTTON_NONE;
    if (mode == BUTTON_TEST || mode == BUTTON_OTA) return BUTTON_NONE;
    const uint64_t held = now - keys->pressed_us;
    if (mode == BUTTON_ALARM) {
        if (held >= 3000000 || raw == BOTH) keys->consumed = true;
        return BUTTON_NONE;
    }
    button_event_t event = BUTTON_NONE;
    if (mode == BUTTON_NORMAL) {
        if (raw == BOTH && held >= 3000000) event = BUTTON_MENU;
        if (raw == SW2 && held >= 5000000) event = BUTTON_WIFI;
    } else if (raw == SW1 && held >= 3000000) {
        event = BUTTON_SAVE;
    } else if (raw == SW2 && held >= keys->repeat_us) {
        if (mode == BUTTON_RESET) {
            keys->consumed = true;
            return BUTTON_NONE;
        }
        if (mode == BUTTON_NUMBER) {
            keys->repeated = true;
            // Păstrăm faza și sărim peste perioadele ratate, fără rafale.
            if (held < 3000000) {
                keys->repeat_us = 500000 + ((held - 500000) / 200000 + 1) * 200000;
                if (keys->repeat_us > 3000000) keys->repeat_us = 3000000;
            } else {
                keys->repeat_us = (held / 50000 + 1) * 50000;
            }
            return BUTTON_INCREMENT;
        }
        event = BUTTON_INCREMENT;
    }
    if (event != BUTTON_NONE) keys->consumed = true;
    return event;
}

void buttons_apply_page(clock_core_t *core, button_event_t event)
{
    if (event == BUTTON_AUTO) {
        clock_core_auto(core);
    } else if (event == BUTTON_MANUAL) {
        clock_page_t next = CLOCK_PAGE_TIME;
        if (core->manual && core->page == CLOCK_PAGE_TIME) next = CLOCK_PAGE_DATE;
        if (core->manual && core->page == CLOCK_PAGE_DATE) next = CLOCK_PAGE_TEMPERATURE;
        clock_core_select(core, next);
    }
}
