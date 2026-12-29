#pragma once
#include "buttons.h"
#include "settings.h"

typedef struct {
    settings_t active, draft;
    bool saving, reset_armed;
    unsigned code;
    uint64_t activity_us, label_until, error_until;
} menu_t;

void menu_init(menu_t *menu);
button_mode_t menu_mode(const menu_t *menu);
brightness_limits_t menu_limits(const menu_t *menu);
// True indică o cerere de salvare validată, încă neconfirmată.
bool menu_update(menu_t *menu, clock_core_t *core, uint64_t now, button_event_t event, bool held);
void menu_complete(menu_t *menu, clock_core_t *core, uint64_t now,
                   bool success, const settings_t *active);
void menu_render(const menu_t *menu, clock_core_t *core, uint64_t now);
