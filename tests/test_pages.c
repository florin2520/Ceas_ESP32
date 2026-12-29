#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "clock_core.h"
void check_buttons(void);
void check_menu(void);
void check_wifi_credentials(void);
void check_network_config(void);
void check_time_sync(void);
void check_alarm(void);
void check_status(void);
void check_hardware_tests(void);
void check_ota(void);
void check_ota_transfer(void);

static const struct tm sample = {.tm_hour = 12, .tm_min = 34, .tm_mon = 2, .tm_mday = 5};

static void expect_page(clock_core_t *core, uint64_t now, clock_page_t page)
{
    static const uint8_t frames[][4] = {
        {6, 0x5b, 0x4f, 0x66}, {0, 0x6d, 0x54, 0x77}, {0x5b, 0x4f, 0x63, 0x39}
    };
    clock_core_step(core, now, &sample, true);
    assert(core->page == page && !memcmp(core->frame.segments, frames[page], 4));
    assert(core->frame.separator_pct == (page == CLOCK_PAGE_TIME && now % 1000000 < 500000
        ? brightness_defaults.separator_min : 0));
}

static uint64_t cycle(clock_core_t *core, uint64_t start, unsigned time_s, unsigned date_s,
                      unsigned temperature_s)
{
    const uint64_t date = start + time_s * 1000000ULL;
    const uint64_t temperature = date + date_s * 1000000ULL;
    const uint64_t end = temperature + temperature_s * 1000000ULL;
    expect_page(core, start, CLOCK_PAGE_TIME);
    expect_page(core, date - 1, CLOCK_PAGE_TIME);
    expect_page(core, date, CLOCK_PAGE_DATE);
    expect_page(core, temperature - 1, CLOCK_PAGE_DATE);
    expect_page(core, temperature, CLOCK_PAGE_TEMPERATURE);
    expect_page(core, end - 1, CLOCK_PAGE_TEMPERATURE);
    expect_page(core, end, CLOCK_PAGE_TIME);
    return end;
}

void check_pages(void)
{
    clock_core_t core;
    clock_core_init(&core);
    clock_core_set_temperature(&core, true, 23 * 16, 0);
    uint64_t now = 5000123456ULL;
    clock_core_step(&core, now - 1, NULL, false);
    assert(!core.cycle_started && !core.frame.separator_pct);
    now = cycle(&core, now, 20, 5, 5);
    now = cycle(&core, now, 20, 5, 5);
    assert(clock_core_set_durations(&core, (clock_durations_t){20, 8, 5}));
    now = cycle(&core, now, 20, 8, 5);
    assert(!clock_core_set_durations(&core, (clock_durations_t){20, 0, 5}));
    assert(!clock_core_set_durations(&core, (clock_durations_t){20, 8, 0}));
    assert(!clock_core_set_durations(&core, (clock_durations_t){0, 8, 5}));
    assert(clock_core_set_durations(&core, (clock_durations_t){20, 8, 5}));
    now += 33ULL * 1000000 * 1000 + 27999999;
    expect_page(&core, now, CLOCK_PAGE_DATE);
    expect_page(&core, ++now, CLOCK_PAGE_TEMPERATURE);
    assert(clock_core_set_durations(&core, (clock_durations_t){1, 1, 1}));
    now = cycle(&core, now, 1, 1, 1);
    for (unsigned page = CLOCK_PAGE_TIME; page <= CLOCK_PAGE_TEMPERATURE; ++page) {
        assert(clock_core_select(&core, page));
        expect_page(&core, now, page);
        now += 61000000;
        expect_page(&core, now, page);
        struct tm changed = sample;
        changed.tm_min++;
        changed.tm_mday++;
        clock_core_set_temperature(&core, false, 0, 0);
        clock_core_step(&core, now, &changed, true);
        if (page == CLOCK_PAGE_TIME) assert(core.frame.segments[3] == 0x6d);
        if (page == CLOCK_PAGE_DATE) assert(core.frame.segments[1] == 0x7d);
        if (page == CLOCK_PAGE_TEMPERATURE) {
            assert(!memcmp(core.frame.segments, (uint8_t[]){0, 0x79, 0x50, 0x50}, 4));
        }
        clock_core_set_temperature(&core, true, 23 * 16, 0);
        expect_page(&core, now, page);
        clock_core_auto(&core);
        now = cycle(&core, now, 1, 1, 1);
    }
    assert(!clock_core_select(&core, (clock_page_t)99));
    clock_core_step(&core, now + 1000000, &sample, false);
    assert(core.page == CLOCK_PAGE_DATE && (core.frame.segments[1] & 0x80));
    clock_core_step(&core, now + 2000000, NULL, false);
    assert(!core.cycle_started && !core.frame.separator_pct);
    expect_page(&core, now + 4000000, CLOCK_PAGE_TIME);
    puts("SIM T3.02 OK");
    check_buttons();
    check_menu();
    check_wifi_credentials();
    check_network_config();
    check_time_sync();
    check_alarm();
    check_status();
    check_hardware_tests();
    check_ota();
    check_ota_transfer();
}
