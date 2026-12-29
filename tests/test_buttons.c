#include <assert.h>
#include <stdio.h>
#include "buttons.h"

static buttons_t keys;

static button_event_t at(unsigned ms, unsigned mask, button_mode_t mode)
{
    return buttons_poll(&keys, ms * 1000ULL, mask & 1, mask & 2, mode);
}

static button_event_t change(unsigned ms, unsigned mask, button_mode_t mode)
{
    assert(at(ms, mask, mode) == BUTTON_NONE);
    assert(at(ms + 29, mask, mode) == BUTTON_NONE);
    return at(ms + 30, mask, mode);
}

void check_buttons(void)
{
    assert(at(0, 1, BUTTON_NORMAL) == BUTTON_NONE);
    assert(at(10, 0, BUTTON_NORMAL) == BUTTON_NONE);
    assert(change(20, 1, BUTTON_NORMAL) == BUTTON_NONE);
    assert(change(80, 0, BUTTON_NORMAL) == BUTTON_MANUAL);
    assert(change(140, 2, BUTTON_NORMAL) == BUTTON_NONE);
    assert(change(230, 0, BUTTON_NORMAL) == BUTTON_AUTO);
    assert(change(300, 2, BUTTON_NORMAL) == BUTTON_NONE);
    assert(at(5329, 2, BUTTON_NORMAL) == BUTTON_NONE);
    assert(at(5330, 2, BUTTON_NORMAL) == BUTTON_WIFI);
    assert(change(5500, 0, BUTTON_NORMAL) == BUTTON_NONE);
    assert(change(5600, 1, BUTTON_NORMAL) == BUTTON_NONE);
    assert(change(5700, 3, BUTTON_NORMAL) == BUTTON_NONE);
    assert(at(8729, 3, BUTTON_NORMAL) == BUTTON_NONE);
    assert(at(8730, 3, BUTTON_NORMAL) == BUTTON_MENU);
    assert(change(8900, 2, BUTTON_NUMBER) == BUTTON_NONE);
    assert(change(9600, 0, BUTTON_NUMBER) == BUTTON_NONE);
    assert(change(9700, 1, BUTTON_NUMBER) == BUTTON_NONE);
    assert(change(9800, 0, BUTTON_NUMBER) == BUTTON_NEXT);
    assert(change(9900, 2, BUTTON_NUMBER) == BUTTON_NONE);
    assert(change(9980, 0, BUTTON_NUMBER) == BUTTON_INCREMENT);
    assert(change(10100, 2, BUTTON_NUMBER) == BUTTON_NONE);
    for (unsigned ms = 10; ms <= 3300; ms += 10) {
        bool step = ms >= 3000 ? ms % 50 == 0 : ms >= 500 && (ms - 500) % 200 == 0;
        assert(at(10130 + ms, 2, BUTTON_NUMBER) == (step ? BUTTON_INCREMENT : BUTTON_NONE));
    }
    assert(change(13470, 0, BUTTON_NUMBER) == BUTTON_NONE);
    assert(change(13600, 2, BUTTON_SWITCH) == BUTTON_NONE);
    assert(at(14130, 2, BUTTON_SWITCH) == BUTTON_INCREMENT);
    assert(at(18630, 2, BUTTON_SWITCH) == BUTTON_NONE);
    assert(change(18700, 0, BUTTON_SWITCH) == BUTTON_NONE);
    assert(change(18800, 1, BUTTON_SWITCH) == BUTTON_NONE);
    assert(at(21830, 1, BUTTON_SWITCH) == BUTTON_SAVE);
    assert(change(22000, 0, BUTTON_NORMAL) == BUTTON_NONE);
    for (unsigned p = 0; p < 3; p++) {
        clock_core_t core;
        clock_core_init(&core);
        core.page = p;
        for (unsigned i = 0; i < 4; i++) {
            buttons_apply_page(&core, BUTTON_MANUAL);
            assert(core.manual && core.page == i % 3);
        }
        buttons_apply_page(&core, BUTTON_AUTO);
        assert(!core.manual && core.page == CLOCK_PAGE_TIME);
    }
    puts("SIM T3.04 OK");
}
