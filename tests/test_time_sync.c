#include "../components/connectivity/time_sync.h"
#include "clock_core.h"
#include <assert.h>
#include <stdio.h>

void check_time_sync(void)
{
    assert(time_zone_init());
    time_anchor_t anchor = {0};
    time_t utc, last;
    assert(!time_anchor_read(&anchor, 1000000, &utc, &last));
    assert(!time_anchor_update(&anchor, 0, 1000000));
    // 29 martie 2026 la 00:59 UTC și trecerea la ora de vară.
    const int64_t spring = INT64_C(1774745940000000);
    assert(time_anchor_update(&anchor, spring, 1000000));
    assert(time_anchor_read(&anchor, 1000000, &utc, &last));
    assert(utc == spring / 1000000 && last == utc);
    struct tm local;
    assert(localtime_r(&utc, &local) && local.tm_hour == 2 && local.tm_min == 59 && !local.tm_isdst);
    // Fără răspuns NTP nou, timpul avansează după contorul monoton.
    assert(time_anchor_read(&anchor, 61000000, &utc, &last));
    assert(localtime_r(&utc, &local) && local.tm_hour == 4 && local.tm_min == 0 && local.tm_isdst);
    assert(last == spring / 1000000);
    assert(!time_anchor_update(&anchor, 0, 62000000));
    assert(time_anchor_read(&anchor, 62000000, &utc, &last) && utc == spring / 1000000 + 61);

    // 25 octombrie 2026 la 00:59 UTC și revenirea la ora standard.
    const int64_t autumn = INT64_C(1792889940000000);
    assert(time_anchor_update(&anchor, autumn, 70000000));
    assert(time_anchor_read(&anchor, 70000000, &utc, &last));
    assert(localtime_r(&utc, &local) && local.tm_hour == 3 && local.tm_min == 59 && local.tm_isdst);
    assert(time_anchor_read(&anchor, 130000000, &utc, &last));
    assert(localtime_r(&utc, &local) && local.tm_hour == 3 && local.tm_min == 0 && !local.tm_isdst);

    // O corecție a orei nu modifică termenul monoton al paginii automatice.
    clock_core_t core;
    clock_core_init(&core);
    clock_core_step(&core, 0, NULL, false);
    assert(!core.time_valid && core.frame.segments[0] == 0x80);
    clock_core_step(&core, 1000000, &local, true);
    assert(core.time_valid && core.page == CLOCK_PAGE_TIME);
    local.tm_hour = 22;
    local.tm_min = 37;
    clock_core_step(&core, 2000000, &local, false);
    assert(core.page == CLOCK_PAGE_TIME && !core.frame.separator_pct &&
           (core.frame.segments[1] & 0x80));
    clock_core_step(&core, 20999999, &local, false);
    assert(core.page == CLOCK_PAGE_TIME);
    clock_core_step(&core, 21000000, &local, true);
    assert(core.page == CLOCK_PAGE_DATE);
    puts("SIM T4.06 TIME OK");
}
