#include "menu.h"
#include <string.h>

extern const uint8_t clock_digits[10];

void menu_init(menu_t *m)
{
    *m = (menu_t){0};
    settings_defaults(&m->active);
}

button_mode_t menu_mode(const menu_t *m)
{
    if (!m->code) return BUTTON_NORMAL;
    if (m->code == 11) return BUTTON_RESET;
    return m->code == 10 || m->code >= 15 ? BUTTON_SWITCH : BUTTON_NUMBER;
}

brightness_limits_t menu_limits(const menu_t *m)
{
    const int16_t *v = m->active.value;
    return (brightness_limits_t){v[5], v[6], v[7], v[8]};
}

bool menu_update(menu_t *m, clock_core_t *core, uint64_t now, button_event_t event, bool held)
{
    if (m->saving) return false;
    if (!m->code) {
        if (event != BUTTON_MENU || !core->time_valid) return false;
        m->draft = m->active;
        m->reset_armed = false;
        m->code = 1;
        m->activity_us = now;
        m->label_until = now + 1000000;
        m->error_until = 0;
        return false;
    }
    if (held || event != BUTTON_NONE) m->activity_us = now;
    if (now - m->activity_us >= 30000000 || !core->time_valid) {
        m->code = 0;
        return false;
    }
    int16_t *v = m->draft.value;
    const unsigned p = m->code;
    if (event == BUTTON_NEXT) {
        m->reset_armed = false;
        m->code = p + 1;
        if (p == 21 || (p == 14 && v[14] != 5)) m->code = 1;
        m->label_until = now + 1000000;
        m->error_until = 0;
    } else if (event == BUTTON_INCREMENT) {
        if (p == 11) m->reset_armed = !m->reset_armed;
        else settings_increment(&m->draft, p);
        m->label_until = m->error_until = 0;
    } else if (event == BUTTON_SAVE) {
        if (p == 11 && !m->reset_armed) return false;
        if (p != 11 && !settings_valid(&m->draft)) {
            m->error_until = now + 1000000;
            return false;
        }
        m->saving = true;
        return true;
    }
    return false;
}

void menu_complete(menu_t *m, clock_core_t *core, uint64_t now,
                   bool success, const settings_t *active)
{
    m->saving = false;
    m->reset_armed = false;
    m->active = *active;
    const int16_t *v = active->value;
    clock_core_set_durations(core, (clock_durations_t){v[1], v[2], v[3]});
    if (core->light_known) clock_core_set_light(core, core->light_anchor, menu_limits(m));
    if (success) m->code = 0;
    else {
        m->activity_us = now;
        m->error_until = now + 1000000;
        // La conflict, următoarea editare pornește din copia actuală.
        if (m->draft.revision != active->revision) m->draft = *active;
    }
}

void menu_render(const menu_t *m, clock_core_t *core, uint64_t now)
{
    if (!m->code) return;
    uint8_t s[4] = {0};
    const uint8_t *d = clock_digits;
    int n = m->draft.value[m->code];
    if (m->saving) {
        s[0] = s[1] = s[2] = s[3] = 0x40;
    } else if (now < m->error_until) {
        s[1] = 0x79;
        s[2] = s[3] = 0x50;
    } else if (m->code == 11 && m->reset_armed) {
        s[1] = 0x50;
        s[2] = 0x6d;
        s[3] = 0x78;
    } else if (now < m->label_until || m->code == 11) {
        s[1] = 0x73;
        s[2] = d[m->code / 10];
        s[3] = d[m->code % 10];
    } else if (menu_mode(m) == BUTTON_SWITCH) {
        s[n ? 2 : 1] = d[0];
        if (!n) s[2] = 0x71;
        s[3] = n ? 0x54 : 0x71;
    } else if (m->code == 4) {
        if (n < 0) {
            s[1] = 0x40;
            n = -n;
        }
        s[2] = d[n / 10] | 0x80;
        s[3] = d[n % 10];
    } else {
        if (n >= 100) s[1] = d[n / 100];
        if (n >= 10 || m->code == 12 || m->code == 13) s[2] = d[n / 10 % 10];
        s[3] = d[n % 10];
    }
    if (core->frame.separator_pct || memcmp(core->frame.segments, s, sizeof(s))) {
        memcpy(core->frame.segments, s, sizeof(s));
        core->frame.separator_pct = 0;
        core->pending = true;
    }
}
