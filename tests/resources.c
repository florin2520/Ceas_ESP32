#include "buttons.h"
#include "ota_transfer.h"
#include "esp_heap_caps.h"
#include "esp_http_server.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdatomic.h>
#include <stdio.h>

// T8.02. Doar imaginea de măsurare. Rezervele de stivă ESP-IDF sunt în octeți.
static atomic_uint http_reserve;
static atomic_uint http_requests;
static atomic_uint ota_blocks;

esp_err_t __real_status_send(httpd_req_t *req, esp_netif_t *netif);
esp_err_t __wrap_status_send(httpd_req_t *req, esp_netif_t *netif)
{
    const esp_err_t result = __real_status_send(req, netif);
    atomic_store(&http_reserve, uxTaskGetStackHighWaterMark(NULL));
    atomic_fetch_add(&http_requests, 1);
    return result;
}

esp_err_t __real_ota_transfer_write(const uint8_t *data, size_t length);
esp_err_t __wrap_ota_transfer_write(const uint8_t *data, size_t length)
{
    const esp_err_t result = __real_ota_transfer_write(data, length);
    if (result == ESP_OK && atomic_fetch_add(&ota_blocks, 1) % 64 == 0)
        atomic_store(&http_reserve, uxTaskGetStackHighWaterMark(NULL));
    return result;
}

static unsigned reserve(const char *name)
{
    TaskHandle_t task = xTaskGetHandle(name);
    return task ? uxTaskGetStackHighWaterMark(task) : 0;
}

static void report(uint64_t now, bool ota)
{
    const unsigned caps = MALLOC_CAP_8BIT;
    printf("T8.02 ms=%llu ota=%u web=%u blocks=%u heap=%u min=%u largest=%u "
           "control=%u io=%u sensor=%u storage=%u http=%u\n",
           (unsigned long long)(now / 1000), ota, atomic_load(&http_requests), atomic_load(&ota_blocks),
           (unsigned)heap_caps_get_free_size(caps), (unsigned)heap_caps_get_minimum_free_size(caps),
           (unsigned)heap_caps_get_largest_free_block(caps),
           (unsigned)uxTaskGetStackHighWaterMark(NULL), reserve("io_task"), reserve("sensor_task"),
           reserve("storage_task"), atomic_load(&http_reserve));
}

button_event_t __real_buttons_poll(buttons_t *, uint64_t, bool, bool, button_mode_t);
button_event_t __wrap_buttons_poll(buttons_t *keys, uint64_t now, bool sw1, bool sw2, button_mode_t mode)
{
    static uint64_t next_report;
    static bool previous_ota;
    const unsigned old = keys->stable;
    const button_event_t event = __real_buttons_poll(keys, now, sw1, sw2, mode);
    const bool ota = ota_session_transferring();
    if (keys->stable != old) {
        printf("T8.02 key=%u old=%u ota=%u delay_us=%u\n", keys->stable, old, ota,
               (unsigned)(now - keys->changed_us));
    }
    if (now >= next_report || ota != previous_ota) {
        report(now, ota);
        next_report = now + 1000000;
        previous_ota = ota;
    }
    return event;
}

#ifdef RESOURCE_QEMU
void __wrap_board_buttons_read(bool *sw1, bool *sw2)
{
    const int64_t phase = esp_timer_get_time() % 1000000;
    *sw1 = phase < 100000;
    *sw2 = phase >= 500000 && phase < 600000;
}
#endif
