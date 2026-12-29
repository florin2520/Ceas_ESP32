#pragma once
#include "clock_types.h"
#include <stddef.h>
#include "esp_err.h"

enum { OTA_TICKET_BYTES = 16, OTA_DIGEST_BYTES = 32, OTA_MAX_IMAGE_BYTES = 0x1f0000 };
typedef enum {
    OTA_IDLE, OTA_QUEUED, OTA_WAITING, OTA_AUTHORIZED, OTA_RECEIVING,
    OTA_CANCELLED, OTA_EXPIRED, OTA_REJECTED, OTA_VERIFYING, OTA_DONE, OTA_FAILED, OTA_REBOOTING,
} ota_state_t;

typedef struct {
    ota_state_t state;
    int64_t deadline_us;
    bool displayed, released;
    unsigned progress;
    esp_err_t error;
} ota_status_t;

bool ota_session_busy(void);
bool ota_session_request(const uint8_t ticket[OTA_TICKET_BYTES], size_t size,
                         const uint8_t digest[OTA_DIGEST_BYTES], int64_t now);
bool ota_session_status(const uint8_t ticket[OTA_TICKET_BYTES], int64_t now, ota_status_t *status);
bool ota_session_cancel(const uint8_t ticket[OTA_TICKET_BYTES], int64_t now);
bool ota_session_poll(int64_t now, bool allowed);
void ota_session_buttons(int64_t now, unsigned stable, unsigned raw);
bool ota_session_frame(int64_t now, output_frame_t *frame);
void ota_session_displayed(const output_frame_t *frame, bool ready);
// Rezervă confirmarea pentru transferul exact, o singură dată.
bool ota_session_claim(const uint8_t ticket[OTA_TICKET_BYTES], size_t size,
                       const uint8_t digest[OTA_DIGEST_BYTES], int64_t now);
bool ota_session_transferring(void);
void ota_session_progress(size_t written);
void ota_session_verifying(void);
void ota_session_finish(esp_err_t error, int64_t now);
void ota_session_reply_sent(int64_t now);
bool ota_session_restart_ready(int64_t now, bool ringing);
