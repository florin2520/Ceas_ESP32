#pragma once

#include "alarm.h"
#include "clock_io.h"
#include "sensors.h"
#include <stddef.h>

typedef struct {
    int64_t timestamp_us;
    sensor_sample_t temperature;
    light_sample_t light;
    int16_t offset_tenths;
    uint8_t separator_pct;
    alarm_state_t alarm;
    bool settings_ready;
} control_status_t;

// Copii scurte, fără acces la periferice din serverul HTTP.
void status_publish_control(const control_status_t *status);
void status_publish_display(display_status_t status);
display_status_t status_read_display(void);
int status_format_measurements(char *json, size_t size, int64_t now,
                               const control_status_t *control, const display_status_t *display);
