#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "network_config.h"

typedef struct {
    uint32_t revision;
    uint8_t ssid_len, password_len;
    uint8_t ssid[32], password[64];
} wifi_credentials_t;

typedef struct {
    wifi_credentials_t station;
    char ap_password[64];
} wifi_profile_t;

void credentials_clear(void *ptr, unsigned size);
bool credentials_valid(const wifi_credentials_t *credentials);
bool credentials_decode(wifi_credentials_t *draft, const uint8_t *body, unsigned len);
esp_err_t credentials_load(wifi_profile_t *profile);
esp_err_t credentials_save(const wifi_credentials_t *draft);
void credentials_process(void);
esp_err_t portal_start(const wifi_profile_t *profile, const network_settings_t *network);
