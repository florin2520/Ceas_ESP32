#pragma once
#include "network_config.h"
#include "esp_netif.h"

esp_err_t lan_start(esp_netif_t *netif, const network_settings_t *settings);
void lan_stop(void);
bool lan_running(void);
bool lan_take_request(network_settings_t *settings);
void lan_poll_mdns(void);
