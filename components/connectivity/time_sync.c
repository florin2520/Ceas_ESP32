#include "time_sync.h"
#include "connectivity.h"
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include "esp_log.h"
#include "esp_netif_sntp.h"
#include "esp_timer.h"
#include "esp_sntp.h"
#include "freertos/FreeRTOS.h"

static const char *const TAG = "time_sync";
static portMUX_TYPE anchor_lock = portMUX_INITIALIZER_UNLOCKED;
static time_anchor_t state;
static atomic_bool online, allowed_now;
static atomic_uint generation;
static atomic_uint interval_minutes = 30;
static bool timezone_ready;

bool time_anchor_update(time_anchor_t *a, int64_t utc_us, int64_t monotonic_us)
{
    // Limite plauzibile pentru dispozitiv, în era de timp SNTP acceptată de IDF.
    const int64_t first = INT64_C(1704067200000000); // 2024-01-01 UTC
    const int64_t last = INT64_C(4102444800000000);  // 2100-01-01 UTC
    if (utc_us < first || utc_us >= last || monotonic_us < 0) return false;
    *a = (time_anchor_t){.valid = true, .utc_us = utc_us, .monotonic_us = monotonic_us};
    return true;
}

bool time_anchor_read(const time_anchor_t *a, int64_t monotonic_us,
                      time_t *utc, time_t *last_sync)
{
    if (!a->valid || monotonic_us < a->monotonic_us) return false;
    if (utc) *utc = (a->utc_us + monotonic_us - a->monotonic_us) / 1000000;
    if (last_sync) *last_sync = a->utc_us / 1000000;
    return true;
}

bool time_zone_init(void)
{
    // România: EET UTC+2, EEST UTC+3; ultimele duminici din martie și octombrie.
    if (setenv("TZ", "EET-2EEST,M3.5.0/3,M10.5.0/4", 1) != 0) return false;
    tzset();
    return true;
}

void time_sync_init(void)
{
    timezone_ready = time_zone_init();
    if (!timezone_ready) ESP_LOGE(TAG, "Fus orar indisponibil");
}

void time_sync_set_online(bool value)
{
    bool previous = atomic_exchange(&online, value);
    if (value || previous != value) atomic_fetch_add(&generation, 1);
}

void connectivity_set_ntp_interval(unsigned minutes)
{
    if (minutes >= 1 && minutes <= 999) atomic_store(&interval_minutes, minutes);
}

static void synchronized(struct timeval *tv)
{
    if (!atomic_load(&online) || !atomic_load(&allowed_now)) return;
    if (tv->tv_usec < 0 || tv->tv_usec >= 1000000) return;
    int64_t now = esp_timer_get_time();
    bool valid;
    portENTER_CRITICAL(&anchor_lock);
    valid = time_anchor_update(&state, (int64_t)tv->tv_sec * 1000000 + tv->tv_usec, now);
    portEXIT_CRITICAL(&anchor_lock);
    if (valid) {
        struct tm local;
        time_t seconds = tv->tv_sec;
        if (localtime_r(&seconds, &local)) {
            ESP_LOGI(TAG, "Sincronizare NTP reusita %04d-%02d-%02d %02d:%02d:%02d, interval %u min",
                     local.tm_year + 1900, local.tm_mon + 1, local.tm_mday, local.tm_hour,
                     local.tm_min, local.tm_sec, (unsigned)atomic_load(&interval_minutes));
        }
    } else {
        ESP_LOGW(TAG, "Raspuns NTP cu data neplauzibila; ora acceptata anterior se pastreaza");
    }
}

static bool snapshot(time_t *utc, time_t *last_sync)
{
    time_anchor_t copy;
    portENTER_CRITICAL(&anchor_lock);
    copy = state;
    portEXIT_CRITICAL(&anchor_lock);
    return time_anchor_read(&copy, esp_timer_get_time(), utc, last_sync);
}

bool connectivity_time_snapshot(struct tm *local, bool *connected)
{
    *connected = atomic_load(&online);
    time_t utc;
    return snapshot(&utc, NULL) && localtime_r(&utc, local) != NULL;
}

bool time_sync_last(time_t *utc)
{
    return snapshot(NULL, utc);
}

void time_sync_poll(bool allowed, const char *server)
{
    // Numai network_task pornește și oprește SNTP.
    static bool running;
    static unsigned applied_generation, applied_interval;
    static char applied_server[254];
    static int64_t retry_at;
    unsigned g = atomic_load(&generation), interval = atomic_load(&interval_minutes);
    bool enable = timezone_ready && allowed && atomic_load(&online);
    bool changed = g != applied_generation || interval != applied_interval ||
                   strcmp(server, applied_server);
    if (running && (!enable || changed)) {
        atomic_store(&allowed_now, false);
        esp_netif_sntp_deinit();
        running = false;
    }
    if (!enable || running || esp_timer_get_time() < retry_at) return;
    // lwIP păstrează pointerul la numele serverului pe durata serviciului.
    strcpy(applied_server, server);
    applied_interval = interval;
    applied_generation = g;
    esp_sntp_set_sync_interval(interval * 60000U);
    esp_sntp_config_t config = ESP_NETIF_SNTP_DEFAULT_CONFIG(applied_server);
    config.wait_for_sync = false;
    config.sync_cb = synchronized;
    atomic_store(&allowed_now, true);
    esp_err_t err = esp_netif_sntp_init(&config);
    if (err == ESP_OK) {
        running = true;
        ESP_LOGI(TAG, "SNTP pornit; interval %u min", interval);
    } else {
        atomic_store(&allowed_now, false);
        retry_at = esp_timer_get_time() + 10000000;
        ESP_LOGW(TAG, "Pornire SNTP (%s)", esp_err_to_name(err));
    }
}
