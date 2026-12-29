#include "settings.h"
#include <string.h>
#include <stdlib.h>
#include <errno.h>

bool settings_same_alarm(const settings_t *a, const settings_t *b)
{
    return memcmp(&a->value[12], &b->value[12], 10 * sizeof(a->value[0])) == 0;
}

static const struct { int16_t low, high, initial; } params[] = {
    [1] = {1,99,20}, {1,99,5}, {1,99,5}, {-99,99,0},
    [5] = {0,15,0}, {0,15,15}, {2,100,2}, {2,100,50},
    [9] = {1,999,30}, {0,1,0},
    [12] = {0,23,7}, {0,59,0}, {0,5,0},
    [15 ... 21] = {0,1,0},
    [22] = {0,3,0},
};


void settings_defaults(settings_t *s)
{
    *s = (settings_t){0};
    for (unsigned i = 1; i <= 22; ++i) s->value[i] = params[i].initial;
}

bool settings_valid(const settings_t *settings)
{
    const int16_t *v = settings->value;
    if (v[0] != 0) return false;
    for (unsigned i = 1; i <= 22; ++i) {
        if (v[i] < params[i].low || v[i] > params[i].high) return false;
    }
    if (v[5] > v[6] || v[7] > v[8]) return false;
    if (v[14] != 5) return true;
    for (unsigned i = 15; i <= 21; ++i) {
        if (v[i]) return true;
    }
    return false;
}

bool settings_decode(settings_t *settings, const char *body)
{
    settings_t draft = {0};
    const char *p = body;
    for (unsigned i = 0; i <= 22; ++i) {
        if ((*p < '0' || *p > '9') && !(i && *p == '-')) return false;
        char *end;
        errno = 0;
        long long value = strtoll(p, &end, 10);
        if (errno || end == p || *end != (i == 22 ? '\0' : ',')) return false;
        if (!i) {
            if (value < 0 || value > UINT32_MAX) return false;
            draft.revision = value;
        } else {
            if (value < INT16_MIN || value > INT16_MAX) return false;
            draft.value[i] = value;
        }
        p = end + 1;
    }
    if (!settings_valid(&draft)) return false;
    *settings = draft;
    return true;
}


void settings_increment(settings_t *s, unsigned p)
{
    if (!p || p == 11 || p > 21) return;
    int16_t *v = s->value;
    int low = p == 6 || p == 8 ? v[p-1] : params[p].low;
    int high = p == 5 || p == 7 ? v[p+1] : params[p].high;
    v[p] = v[p] >= high ? low : v[p] + 1;
}
