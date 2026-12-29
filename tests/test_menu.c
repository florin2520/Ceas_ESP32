#include "menu.h"
#include <assert.h>
#include <stdio.h>

void check_menu(void)
{
    clock_core_t core;
    clock_core_init(&core);
    menu_t m;
    menu_init(&m);
    uint64_t now = 0;
    assert(!menu_update(&m, &core, now, BUTTON_MENU, false) && !m.code);
    const struct tm t = {.tm_hour = 12, .tm_min = 34};
    clock_core_step(&core, now, &t, true);
    menu_update(&m, &core, now, BUTTON_MENU, true);
    assert(m.code == 1 && menu_mode(&m) == BUTTON_NUMBER);
    menu_render(&m, &core, now);
    const uint8_t *s = core.frame.segments;
    assert(s[1] == 0x73 && s[2] == 0x3f && s[3] == 6 && !core.frame.separator_pct);
    menu_render(&m, &core, 1000000);
    assert(!s[1] && s[2] == 0x5b && s[3] == 0x3f);
    now = 2000000;
    menu_update(&m, &core, now, BUTTON_INCREMENT, false);
    assert(m.active.value[1] == 20 && m.draft.value[1] == 21);
    menu_update(&m, &core, now + 29999999, BUTTON_NONE, false);
    assert(m.code);
    now += 30000000;
    menu_update(&m, &core, now, BUTTON_NONE, false);
    assert(!m.code && m.active.value[1] == 20);
    menu_update(&m, &core, now, BUTTON_MENU, false);
    assert(m.draft.value[1] == 20);
    menu_update(&m, &core, now, BUTTON_INCREMENT, false);
    for (int p = 2; p <= 14; ++p) {
        menu_update(&m, &core, now, BUTTON_NEXT, false);
        assert(m.code == p);
        if (p == 11) {
            assert(menu_mode(&m) == BUTTON_RESET);
            assert(!menu_update(&m, &core, now, BUTTON_SAVE, true));
            menu_update(&m, &core, now, BUTTON_INCREMENT, false);
            menu_render(&m, &core, now);
            assert(m.reset_armed && s[1] == 0x50 && s[2] == 0x6d && s[3] == 0x78);
            menu_update(&m, &core, now, BUTTON_INCREMENT, false);
            assert(!m.reset_armed && !m.draft.value[11]);
        }
        if (p == 4) {
            m.draft.value[p] = 99;
            menu_update(&m, &core, now, BUTTON_INCREMENT, false);
            menu_render(&m, &core, now);
            assert(m.draft.value[p] == -99 && s[1] == 0x40 && s[2] == 0xef);
        }
        if (p == 5 || p == 7) {
            m.draft.value[p] = m.draft.value[p+1];
            menu_update(&m, &core, now, BUTTON_INCREMENT, false);
            assert(m.draft.value[p] == (p == 5 ? 0 : 2));
            menu_update(&m, &core, now, BUTTON_INCREMENT, false);
        }
        if (p == 6 || p == 8) {
            m.draft.value[p] = p == 6 ? 15 : 100;
            menu_update(&m, &core, now, BUTTON_INCREMENT, false);
            assert(m.draft.value[p] == m.draft.value[p-1]);
        }
        if (p == 10) assert(menu_mode(&m) == BUTTON_SWITCH && !m.draft.value[p]);
    }
    menu_update(&m, &core, now, BUTTON_NEXT, false);
    assert(m.code == 1);
    m.code = 14;
    m.draft.value[14] = 5;
    assert(!menu_update(&m, &core, now, BUTTON_SAVE, true));
    menu_render(&m, &core, now);
    assert(s[1] == 0x79 && m.active.value[1] == 20);
    for (int p = 15; p <= 21; ++p) {
        menu_update(&m, &core, now, BUTTON_NEXT, false);
        assert(m.code == p && menu_mode(&m) == BUTTON_SWITCH);
    }
    menu_update(&m, &core, now, BUTTON_INCREMENT, false);
    assert(menu_update(&m, &core, now, BUTTON_SAVE, true));
    assert(m.saving && m.code && m.active.value[1] == 20);
    const char *name = "test_settings";
    settings_store_t store, restored;
    assert(settings_store_load(&store, name) == ESP_OK);
    assert(store.active.revision == 0);
    settings_t invalid = m.draft;
    invalid.value[2] = 0;
    assert(settings_store_save(&store, name, &invalid) == ESP_ERR_INVALID_ARG);
    assert(settings_store_save(&store, name, &m.draft) == ESP_OK);
    assert(store.active.revision == 1);
    assert(settings_store_save(&store, name, &m.draft) == ESP_ERR_INVALID_STATE);
    assert(settings_store_load(&restored, name) == ESP_OK);
    assert(restored.active.revision == 1 && restored.active.value[21]);
    menu_complete(&m, &core, now, true, &restored.active);
    assert(!m.code && m.active.value[21] && core.durations.time_s == 21);
    menu_update(&m, &core, now, BUTTON_MENU, false);
    m.code = 11;
    menu_update(&m, &core, now, BUTTON_INCREMENT, false);
    menu_update(&m, &core, now + 30000000, BUTTON_NONE, false);
    assert(!m.code && !m.saving);
    menu_update(&m, &core, now, BUTTON_MENU, false);
    m.code = 11;
    assert(!m.reset_armed);
    menu_update(&m, &core, now, BUTTON_INCREMENT, false);
    assert(menu_update(&m, &core, now, BUTTON_SAVE, true) && m.reset_armed);
    puts("SIM T3.06 OK");
    puts("SIM T3.05 OK");
}
