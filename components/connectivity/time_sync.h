#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <time.h>

typedef struct {
    bool valid;
    int64_t utc_us, monotonic_us;
} time_anchor_t;

bool time_anchor_update(time_anchor_t *anchor, int64_t utc_us, int64_t monotonic_us);
bool time_anchor_read(const time_anchor_t *anchor, int64_t monotonic_us,
                      time_t *utc, time_t *last_sync);
bool time_zone_init(void);

void time_sync_init(void);
void time_sync_set_online(bool online);
void time_sync_poll(bool allowed, const char *server);
bool time_sync_last(time_t *utc);
