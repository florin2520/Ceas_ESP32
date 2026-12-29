#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "ota_session.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static ota_status_t status(const uint8_t ticket[OTA_TICKET_BYTES], int64_t now)
{
    ota_status_t s;
    assert(ota_session_status(ticket, now, &s));
    return s;
}

void check_ota(void)
{
    uint8_t ticket[OTA_TICKET_BYTES] = {1}, other[OTA_TICKET_BYTES] = {2};
    uint8_t digest[OTA_DIGEST_BYTES] = {0x33}, modified[OTA_DIGEST_BYTES] = {0x34};
    const size_t size = 0x101000;
    output_frame_t frame = {.brightness = 8, .separator_pct = 50};
    const int64_t now = 1000000;
    vTaskSuspendAll();
    assert(!ota_session_request(ticket, 100, digest, now));
    assert(!ota_session_request(ticket, OTA_MAX_IMAGE_BYTES + 4096, digest, now));
    assert(ota_session_request(ticket, size, digest, now));
    assert(!ota_session_request(other, size, digest, now));
    ota_status_t unknown;
    assert(!ota_session_status(other, now, &unknown));
    assert(!ota_session_cancel(other, now));
    assert(!ota_session_claim(ticket, size, digest, now));
    assert(ota_session_poll(now, true));
    assert(ota_session_frame(now, &frame));
    assert(!memcmp(frame.segments, (uint8_t[]){0, 0x3e, 0x73, 0x5e}, 4));
    assert(frame.ota_generation && !frame.separator_pct && !frame.buzzer_on);
    output_frame_t stale = frame;
    stale.ota_generation++;
    ota_session_displayed(&stale, true);
    ota_session_displayed(&frame, false);
    assert(!status(ticket, now).displayed);
    // O apăsare începută înainte de apariția UPd nu autorizează instalarea.
    ota_session_buttons(now, 1, 1);
    ota_session_displayed(&frame, true);
    ota_session_buttons(now + 4000000, 1, 1);
    assert(status(ticket, now + 4000000).state == OTA_WAITING && !status(ticket, now + 4000000).released);
    assert(ota_session_frame(now + 4500000, &frame));
    assert(!memcmp(frame.segments, (uint8_t[]){0, 0, 0, 0}, 4));
    ota_session_buttons(now + 5000000, 0, 0);
    assert(status(ticket, now + 5000000).released);
    ota_session_buttons(now + 6000000, 1, 1);
    ota_session_buttons(now + 8000000, 1, 1);
    assert(status(ticket, now + 8000000).state == OTA_WAITING);
    // Eliberarea brută oprește temporizarea chiar înainte de filtrare.
    ota_session_buttons(now + 8999999, 1, 0);
    ota_session_buttons(now + 9000000, 0, 0);
    ota_session_buttons(now + 10000000, 1, 1);
    ota_session_buttons(now + 12999999, 1, 1);
    assert(status(ticket, now + 12999999).state == OTA_WAITING);
    ota_session_buttons(now + 13000000, 1, 1);
    assert(status(ticket, now + 13000000).state == OTA_AUTHORIZED);
    assert(!ota_session_claim(other, size, digest, now + 13000001));
    assert(ota_session_claim(ticket, size, digest, now + 13000002));
    assert(!ota_session_claim(ticket, size, digest, now + 13000003));
    assert(!ota_session_request(ticket, size, digest, now + 13000004));
    assert(ota_session_busy());
    ota_session_finish(ESP_ERR_INVALID_CRC, now + 13000005);
    assert(!ota_session_busy());

    // Cerere nouă, autorizare, imagine schimbată: aprobarea este invalidată.
    const int64_t t = now + 20000000;
    assert(ota_session_request(other, size, digest, t));
    assert(ota_session_poll(t, true));
    assert(ota_session_frame(t, &frame));
    ota_session_displayed(&frame, true);
    ota_session_buttons(t + 1000, 0, 0);
    ota_session_buttons(t + 2000, 1, 1);
    ota_session_buttons(t + 3002000, 1, 1);
    assert(!ota_session_claim(other, size, modified, t + 3002001));
    assert(!ota_session_claim(other, size, digest, t + 3002002));

    ticket[0] = 3;
    assert(ota_session_request(ticket, size, digest, t + 4000000));
    assert(ota_session_poll(t + 4000000, true));
    ota_session_buttons(t + 4000001, 2, 2);
    assert(status(ticket, t + 4000001).state == OTA_CANCELLED);
    ticket[0] = 4;
    assert(ota_session_request(ticket, size, digest, t + 5000000));
    assert(ota_session_poll(t + 5000000, true));
    assert(!ota_session_poll(t + 35000000, true));
    assert(status(ticket, t + 35000000).state == OTA_EXPIRED);
    ticket[0] = 5;
    assert(ota_session_request(ticket, size, digest, t + 36000000));
    assert(!ota_session_poll(t + 36000000, false));
    assert(status(ticket, t + 36000000).state == OTA_REJECTED);
    ticket[0] = 6;
    assert(ota_session_request(ticket, size, digest, t + 37000000));
    assert(ota_session_poll(t + 37000000, true));
    assert(!ota_session_poll(t + 37000001, false));
    assert(status(ticket, t + 37000001).state == OTA_CANCELLED);
    ticket[0] = 7;
    assert(ota_session_request(ticket, size, digest, t + 38000000));
    assert(ota_session_cancel(ticket, t + 38000001));
    assert(status(ticket, t + 38000001).state == OTA_CANCELLED);
    xTaskResumeAll();
    puts("SIM T7.02 AUTH OK");
}
