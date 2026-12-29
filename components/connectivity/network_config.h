#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "esp_err.h"

#define DEFAULT_NTP_SERVER "ro.pool.ntp.org"

typedef struct {
    uint32_t revision, dhcp;
    uint32_t address, mask, gateway, dns; // Ordine numerică gazdă.
    char hostname[64];
    char ntp_server[254];
} network_settings_t;

void network_defaults(network_settings_t *settings);
bool network_valid(const network_settings_t *settings);
bool network_parse_ipv4(const char *text, uint32_t *address);
void network_format_ipv4(uint32_t address, char text[16]);
bool network_decode(network_settings_t *settings, char *body);
bool network_import_v1(network_settings_t *settings, const void *record, size_t size);

// Inițializare și scriere numai din storage_task.
esp_err_t network_store_load(network_settings_t *settings);
esp_err_t network_store_save(const network_settings_t *settings);
void network_store_poll(void);
