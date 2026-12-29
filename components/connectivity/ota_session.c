#include "ota_session.h"
#include "freertos/FreeRTOS.h"
#include "esp_timer.h"
#include <string.h>

enum { CONFIRM_US = 3000000, TIMEOUT_US = 30000000, BLINK_US = 500000 };
static const uint8_t upd[4] = {0, 0x3e, 0x73, 0x5e};
static const uint8_t done[4] = {0x5e, 0x5c, 0x54, 0x79};
static const uint8_t failed[4] = {0, 0x79, 0x50, 0x50};
extern const uint8_t clock_digits[10];
static portMUX_TYPE ota_lock = portMUX_INITIALIZER_UNLOCKED;
static struct {
    ota_status_t status;
    uint8_t ticket[OTA_TICKET_BYTES], digest[OTA_DIGEST_BYTES], generation;
    size_t size;
    int64_t started_us, pressed_us, finished_us, reply_us, done_visible_us, quiet_us;
} session;

static bool authorizing(void)
{
    return session.status.state == OTA_QUEUED || session.status.state == OTA_WAITING ||
           session.status.state == OTA_AUTHORIZED;
}

static bool transferring(void)
{
    return session.status.state == OTA_RECEIVING || session.status.state == OTA_VERIFYING;
}

static bool busy(void)
{
    return authorizing() || transferring() || session.status.state == OTA_DONE || session.status.state == OTA_REBOOTING;
}

static void expire(int64_t now)
{
    if (authorizing() && now >= session.status.deadline_us) session.status.state = OTA_EXPIRED;
}

static bool matches(const uint8_t ticket[OTA_TICKET_BYTES])
{
    return session.status.state != OTA_IDLE && !memcmp(session.ticket, ticket, OTA_TICKET_BYTES);
}

bool ota_session_busy(void)
{
    portENTER_CRITICAL(&ota_lock);
    bool active = busy();
    portEXIT_CRITICAL(&ota_lock);
    return active;
}

bool ota_session_request(const uint8_t ticket[OTA_TICKET_BYTES], size_t size,
                         const uint8_t digest[OTA_DIGEST_BYTES], int64_t now)
{
    // O imagine RSA v2 conține sectoare aliniate, inclusiv sectorul de semnătură.
    if (size <= 4096 || size > OTA_MAX_IMAGE_BYTES || size % 4096) return false;
    portENTER_CRITICAL(&ota_lock);
    expire(now);
    bool accepted = !busy() && !matches(ticket);
    if (accepted) {
        memcpy(session.ticket, ticket, OTA_TICKET_BYTES);
        memcpy(session.digest, digest, OTA_DIGEST_BYTES);
        session.size = size;
        if (++session.generation == 0) ++session.generation;
        session.started_us = now;
        session.pressed_us = 0;
        session.finished_us = session.reply_us = session.done_visible_us = session.quiet_us = 0;
        session.status = (ota_status_t){.state = OTA_QUEUED, .deadline_us = now + TIMEOUT_US};
    }
    portEXIT_CRITICAL(&ota_lock);
    return accepted;
}

bool ota_session_status(const uint8_t ticket[OTA_TICKET_BYTES], int64_t now, ota_status_t *status)
{
    portENTER_CRITICAL(&ota_lock);
    expire(now);
    bool found = matches(ticket);
    if (found) *status = session.status;
    portEXIT_CRITICAL(&ota_lock);
    return found;
}

bool ota_session_cancel(const uint8_t ticket[OTA_TICKET_BYTES], int64_t now)
{
    portENTER_CRITICAL(&ota_lock);
    expire(now);
    bool accepted = authorizing() && matches(ticket);
    if (accepted) session.status.state = OTA_CANCELLED;
    portEXIT_CRITICAL(&ota_lock);
    return accepted;
}

bool ota_session_poll(int64_t now, bool allowed)
{
    portENTER_CRITICAL(&ota_lock);
    expire(now);
    if (authorizing() && !allowed)
        session.status.state = session.status.state == OTA_QUEUED ? OTA_REJECTED : OTA_CANCELLED;
    if (session.status.state == OTA_QUEUED) {
        session.started_us = now;
        session.status.state = OTA_WAITING;
    }
    bool active = busy() || (session.status.state == OTA_FAILED && now - session.finished_us < 2000000);
    portEXIT_CRITICAL(&ota_lock);
    return active;
}

void ota_session_buttons(int64_t now, unsigned stable, unsigned raw)
{
    portENTER_CRITICAL(&ota_lock);
    expire(now);
    if (authorizing() && (stable & 2)) session.status.state = OTA_CANCELLED;
    if (session.status.state == OTA_WAITING && session.status.displayed) {
        // Așteptăm eliberarea ambelor contacte după afișarea UPd.
        if (!stable && !raw) session.status.released = true;
        if (!session.status.released || stable != 1 || raw != 1) {
            session.pressed_us = 0;
        } else if (!session.pressed_us) {
            session.pressed_us = now;
        } else if (now - session.pressed_us >= CONFIRM_US) {
            session.status.state = OTA_AUTHORIZED;
            session.status.deadline_us = now + TIMEOUT_US;
        }
    }
    portEXIT_CRITICAL(&ota_lock);
}

bool ota_session_frame(int64_t now, output_frame_t *frame)
{
    portENTER_CRITICAL(&ota_lock);
    expire(now);
    const ota_state_t state = session.status.state;
    bool active = state == OTA_WAITING || state == OTA_AUTHORIZED || transferring() || state == OTA_DONE ||
                  (state == OTA_FAILED && now - session.finished_us < 2000000);
    if (active) {
        if (state == OTA_DONE) memcpy(frame->segments, done, 4);
        else if (state == OTA_FAILED) memcpy(frame->segments, failed, 4);
        else if (transferring()) {
            unsigned p = session.status.progress;
            frame->segments[0] = 0x73; // P, urmat de procentul în cifre.
            frame->segments[1] = p >= 100 ? clock_digits[p / 100] : 0;
            frame->segments[2] = p >= 10 ? clock_digits[p / 10 % 10] : 0;
            frame->segments[3] = clock_digits[p % 10];
        } else if (state == OTA_AUTHORIZED || (now - session.started_us) / BLINK_US % 2 == 0)
            memcpy(frame->segments, upd, sizeof(upd));
        else memset(frame->segments, 0, sizeof(upd));
        frame->separator_pct = 0;
        frame->buzzer_on = false;
        frame->buzzer_until_us = 0;
        frame->ota_generation = session.generation;
    }
    portEXIT_CRITICAL(&ota_lock);
    return active;
}

void ota_session_displayed(const output_frame_t *frame, bool ready)
{
    if (!ready || !frame->ota_generation) return;
    portENTER_CRITICAL(&ota_lock);
    if (frame->ota_generation == session.generation) {
        if (session.status.state == OTA_WAITING && !memcmp(frame->segments, upd, 4)) session.status.displayed = true;
        if (session.status.state == OTA_DONE && !memcmp(frame->segments, done, 4) && !session.done_visible_us)
            session.done_visible_us = esp_timer_get_time();
    }
    portEXIT_CRITICAL(&ota_lock);
}

bool ota_session_claim(const uint8_t ticket[OTA_TICKET_BYTES], size_t size,
                       const uint8_t digest[OTA_DIGEST_BYTES], int64_t now)
{
    portENTER_CRITICAL(&ota_lock);
    expire(now);
    bool accepted = false;
    if (session.status.state == OTA_AUTHORIZED && matches(ticket)) {
        accepted = session.size == size && !memcmp(session.digest, digest, OTA_DIGEST_BYTES);
        session.status.state = accepted ? OTA_RECEIVING : OTA_REJECTED;
        session.status.progress = 0;
    }
    portEXIT_CRITICAL(&ota_lock);
    return accepted;
}

bool ota_session_transferring(void)
{
    portENTER_CRITICAL(&ota_lock);
    bool active = transferring();
    portEXIT_CRITICAL(&ota_lock);
    return active;
}

void ota_session_progress(size_t written)
{
    portENTER_CRITICAL(&ota_lock);
    if (session.status.state == OTA_RECEIVING && written <= session.size)
        session.status.progress = written * 100 / session.size;
    portEXIT_CRITICAL(&ota_lock);
}

void ota_session_verifying(void)
{
    portENTER_CRITICAL(&ota_lock);
    if (session.status.state == OTA_RECEIVING) session.status.state = OTA_VERIFYING;
    portEXIT_CRITICAL(&ota_lock);
}

void ota_session_finish(esp_err_t error, int64_t now)
{
    portENTER_CRITICAL(&ota_lock);
    if (transferring()) {
        session.status.error = error;
        session.status.state = error == ESP_OK ? OTA_DONE : OTA_FAILED;
        session.finished_us = now;
    }
    portEXIT_CRITICAL(&ota_lock);
}

void ota_session_reply_sent(int64_t now)
{
    portENTER_CRITICAL(&ota_lock);
    if (session.status.state == OTA_DONE) session.reply_us = now;
    portEXIT_CRITICAL(&ota_lock);
}

bool ota_session_restart_ready(int64_t now, bool ringing)
{
    portENTER_CRITICAL(&ota_lock);
    bool restart = false;
    if (session.status.state == OTA_DONE) {
        if (ringing) session.quiet_us = session.done_visible_us = 0;
        else if (!session.quiet_us) session.quiet_us = now;
        if (!ringing && (session.reply_us || now - session.finished_us >= 5000000) &&
            ((session.done_visible_us && now - session.done_visible_us >= 2000000) ||
             (!session.done_visible_us && now - session.quiet_us >= 5000000)) &&
            (!session.reply_us || now - session.reply_us >= 1000000)) {
            session.status.state = OTA_REBOOTING;
            restart = true;
        }
    }
    portEXIT_CRITICAL(&ota_lock);
    return restart;
}
