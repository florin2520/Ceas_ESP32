#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

enum { LIGHT_WINDOW = 10 };
typedef struct {
    uint16_t history[LIGHT_WINDOW];
    unsigned sum, count, index;
    int64_t next_us;
} light_state_t;

typedef struct {
    int64_t timestamp_us;
    uint16_t raw, filtered;
    esp_err_t error;
} light_sample_t;

bool light_poll(light_state_t *state, int64_t now_us, light_sample_t *sample);

typedef struct {
    int64_t timestamp_us;
    int16_t raw_sixteenths;
    bool valid;
    esp_err_t error;
} sensor_sample_t;

typedef struct {
    int64_t next_us;
    bool initialized;
    bool converting;
} temperature_state_t;

// Returnează true numai când există un rezultat nou, inclusiv o eroare.
bool sensors_poll(temperature_state_t *state, int64_t now_us, sensor_sample_t *sample);
