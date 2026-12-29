#pragma once
#include "ota_session.h"

enum { OTA_CHUNK_BYTES = 1024 };

// Canal unic între serverul HTTP și sarcina de stocare.
esp_err_t ota_transfer_init(void);
esp_err_t ota_transfer_begin(const uint8_t ticket[OTA_TICKET_BYTES], size_t size,
                             const uint8_t digest[OTA_DIGEST_BYTES]);
esp_err_t ota_transfer_write(const uint8_t *data, size_t length);
esp_err_t ota_transfer_end(void);
void ota_transfer_abort(esp_err_t error);
void ota_transfer_storage_poll(void);
