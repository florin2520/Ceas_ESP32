#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

typedef struct {
    uint32_t revision;
    int16_t value[23];
} settings_t;

typedef struct {
    uint32_t day;      // Anul local * 512 + ziua din an; 0 = nicio declanșare.
    uint16_t minute;
    uint16_t reserved;
} alarm_occurrence_t;

void settings_defaults(settings_t *settings);
bool settings_valid(const settings_t *settings);
void settings_increment(settings_t *settings, unsigned code);
bool settings_same_alarm(const settings_t *a, const settings_t *b);
// Revizia urmată de P01–P22, separate prin virgule. P11 trebuie să fie zero.
bool settings_decode(settings_t *settings, const char *body);

// Acces exclusiv din sarcina de stocare.
typedef struct {
    settings_t active;
    alarm_occurrence_t last_alarm;
    bool writable;
} settings_store_t;

esp_err_t settings_store_load(settings_store_t *store, const char *name);
esp_err_t settings_store_save(settings_store_t *store, const char *name,
                              const settings_t *draft);
esp_err_t settings_store_mark_alarm(settings_store_t *store, const char *name,
                                    const settings_t *program, alarm_occurrence_t occurrence);
esp_err_t settings_store_disable_alarm(settings_store_t *store, const char *name,
                                       const settings_t *program);
