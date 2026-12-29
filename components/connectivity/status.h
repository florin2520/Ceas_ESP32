#pragma once

#include "public_status.h"
#include "esp_http_server.h"
#include "esp_netif.h"

esp_err_t status_send(httpd_req_t *req, esp_netif_t *netif);
