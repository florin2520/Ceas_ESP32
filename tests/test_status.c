#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "public_status.h"

void check_status(void)
{
    char json[512];
    int64_t now = 20000000;
    control_status_t c = {0};
    display_status_t d = {0};
    assert(status_format_measurements(json, sizeof(json), now, &c, &d) > 0);
    assert(strstr(json, "\"temperature_raw\":null") && strstr(json, "\"ds18b20\":\"Necunoscut\""));
    c.timestamp_us = now;
    c.settings_ready = true;
    c.temperature = (sensor_sample_t){.timestamp_us = now - 10000000, .raw_sixteenths = 390, .valid = true};
    c.offset_tenths = -5;
    c.light = (light_sample_t){.timestamp_us = now, .raw = 2100};
    c.separator_pct = 50;
    c.alarm = ALARM_SNOOZED;
    d = (display_status_t){.timestamp_us = now, .ready = true, .responders = 1, .brightness = 15};
    assert(status_format_measurements(json, sizeof(json), now, &c, &d) > 0);
    assert(strstr(json, "\"temperature_raw\":24.3750") && strstr(json, "\"temperature_corrected\":23.8750"));
    assert(strstr(json, "\"adc\":2100") && strstr(json, "\"digits\":15") && strstr(json, "\"separator\":50"));
    assert(strstr(json, "\"alarm\":\"Amanata\""));
    c.temperature.valid = false;
    c.temperature.error = ESP_ERR_INVALID_CRC;
    d.ready = false; d.error = ESP_ERR_TIMEOUT;
    assert(status_format_measurements(json, sizeof(json), now, &c, &d) > 0);
    assert(strstr(json, "\"temperature_raw\":null") && strstr(json, "\"temperature_corrected\":null"));
    assert(strstr(json, "ESP_ERR_INVALID_CRC") && strstr(json, "ESP_ERR_TIMEOUT") && strstr(json, "\"digits\":null"));
    d.error = ESP_OK; d.responders = 0;
    status_format_measurements(json, sizeof(json), now, &c, &d);
    assert(strstr(json, "Niciun raspuns I2C"));
    d.responders = 8;
    status_format_measurements(json, sizeof(json), now, &c, &d);
    assert(strstr(json, "Adresa diferita de 0x70"));
    d.responders = 9;
    status_format_measurements(json, sizeof(json), now, &c, &d);
    assert(strstr(json, "Mai multe adrese I2C"));
    status_format_measurements(json, sizeof(json), now + 8000000, &c, &d);
    assert(strstr(json, "\"adc\":null") && strstr(json, "\"ht16k33\":\"Neactualizat\""));
    assert(strstr(json, "\"ds18b20\":\"Neactualizat\""));
    puts("SIM T6.06 STATUS OK");
}
