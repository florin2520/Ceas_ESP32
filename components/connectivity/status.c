#include "status.h"
#include "network_config.h"
#include "time_sync.h"
#include "esp_app_desc.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "lwip/sockets.h"
#include <stdio.h>

static portMUX_TYPE status_lock = portMUX_INITIALIZER_UNLOCKED;
static control_status_t control_status;
static display_status_t display_status;

void status_publish_control(const control_status_t *status)
{
    portENTER_CRITICAL(&status_lock);
    control_status = *status;
    portEXIT_CRITICAL(&status_lock);
}

void status_publish_display(display_status_t status)
{
    portENTER_CRITICAL(&status_lock);
    display_status = status;
    portEXIT_CRITICAL(&status_lock);
}

display_status_t status_read_display(void)
{
    portENTER_CRITICAL(&status_lock);
    display_status_t result = display_status;
    portEXIT_CRITICAL(&status_lock);
    return result;
}

static bool fresh(int64_t now, int64_t timestamp, int64_t limit)
{
    return timestamp > 0 && now >= timestamp && now - timestamp <= limit;
}

static const char *sample_state(int64_t timestamp, bool fresh_sample, esp_err_t error)
{
    if (!timestamp) return "Necunoscut";
    if (!fresh_sample) return "Neactualizat";
    return error == ESP_OK ? "OK" : esp_err_to_name(error);
}

int status_format_measurements(char *json, size_t size, int64_t now,
                               const control_status_t *c, const display_status_t *d)
{
    const bool control_fresh = fresh(now, c->timestamp_us, 2000000);
    const bool temp_fresh = control_fresh && fresh(now, c->temperature.timestamp_us, 15000000);
    const bool light_fresh = control_fresh && fresh(now, c->light.timestamp_us, 1000000);
    const bool display_fresh = fresh(now, d->timestamp_us, 7000000);
    char raw[24] = "null", corrected[24] = "null", adc[12] = "null";
    char digits[12] = "null", separator[12] = "null";
    if (temp_fresh && c->temperature.valid && c->temperature.error == ESP_OK) {
        // Rezoluția de 1/16 °C și corecția în zecimi sunt păstrate înainte de rotunjire.
        const double degrees = c->temperature.raw_sixteenths / 16.0;
        snprintf(raw, sizeof(raw), "%.4f", degrees);
        if (c->settings_ready) snprintf(corrected, sizeof(corrected), "%.4f", degrees + c->offset_tenths / 10.0);
    }
    if (light_fresh && c->light.error == ESP_OK) snprintf(adc, sizeof(adc), "%u", c->light.raw);
    if (display_fresh && d->ready) snprintf(digits, sizeof(digits), "%u", d->brightness);
    if (control_fresh) snprintf(separator, sizeof(separator), "%u", c->separator_pct);
    const char *temp_state = sample_state(c->temperature.timestamp_us, temp_fresh,
        c->temperature.valid ? c->temperature.error : c->temperature.error == ESP_OK ? ESP_ERR_INVALID_RESPONSE : c->temperature.error);
    const char *light_state = sample_state(c->light.timestamp_us, light_fresh, c->light.error);
    const char *display_state = sample_state(d->timestamp_us, display_fresh, d->error);
    if (display_fresh && d->error == ESP_OK && !d->ready) {
        if (!d->responders) display_state = "Niciun raspuns I2C";
        else if (d->responders & (d->responders - 1)) display_state = "Mai multe adrese I2C";
        else display_state = "Adresa diferita de 0x70";
    }
    const char *alarm = "Necunoscut";
    if (control_fresh && c->settings_ready) {
        switch (c->alarm) {
        case ALARM_OFF: alarm = "Dezactivata"; break;
        case ALARM_ARMED: alarm = "Activata"; break;
        case ALARM_RINGING: alarm = "Suna"; break;
        case ALARM_SNOOZED: alarm = "Amanata"; break;
        }
    }
    return snprintf(json, size,
        "\"temperature_raw\":%s,\"temperature_corrected\":%s,\"adc\":%s,\"digits\":%s,"
        "\"separator\":%s,\"ds18b20\":\"%s\",\"adc_state\":\"%s\",\"ht16k33\":\"%s\",\"alarm\":\"%s\"",
        raw, corrected, adc, digits, separator, temp_state, light_state, display_state, alarm);
}

static const char *reset_name(void)
{
    switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "Alimentare";
    case ESP_RST_EXT: return "Reset extern";
    case ESP_RST_SW: return "Reset software";
    case ESP_RST_PANIC: return "Exceptie";
    case ESP_RST_INT_WDT: return "Watchdog intreruperi";
    case ESP_RST_TASK_WDT: return "Watchdog sarcina";
    case ESP_RST_WDT: return "Watchdog";
    case ESP_RST_DEEPSLEEP: return "Iesire deep sleep";
    case ESP_RST_BROWNOUT: return "Subtensiune";
    case ESP_RST_SDIO: return "SDIO";
    case ESP_RST_USB: return "USB";
    case ESP_RST_JTAG: return "JTAG";
    case ESP_RST_EFUSE: return "Eroare eFuse";
    case ESP_RST_PWR_GLITCH: return "Perturbare alimentare";
    case ESP_RST_CPU_LOCKUP: return "Blocare CPU";
    default: return "Necunoscuta";
    }
}

esp_err_t status_send(httpd_req_t *req, esp_netif_t *netif)
{
    portENTER_CRITICAL(&status_lock);
    control_status_t c = control_status;
    display_status_t d = display_status;
    portEXIT_CRITICAL(&status_lock);
    const int64_t now = esp_timer_get_time();
    char measurements[512];
    int n = status_format_measurements(measurements, sizeof(measurements), now, &c, &d);
    if (n < 0 || n >= sizeof(measurements)) return ESP_FAIL;
    const esp_app_desc_t *app = esp_app_get_description();
    char ip[16] = "Indisponibil", mac[18] = "Indisponibil", rssi[16] = "null";
    char last_sync[32] = "Nesincronizat";
    esp_netif_ip_info_t info;
    if (esp_netif_get_ip_info(netif, &info) == ESP_OK && info.ip.addr)
        network_format_ipv4(ntohl(info.ip.addr), ip);
    uint8_t address[6];
    if (esp_wifi_get_mac(WIFI_IF_STA, address) == ESP_OK)
        snprintf(mac, sizeof(mac), "%02X:%02X:%02X:%02X:%02X:%02X",
                 address[0], address[1], address[2], address[3], address[4], address[5]);
    wifi_ap_record_t ap;
    if (esp_wifi_sta_get_ap_info(&ap) == ESP_OK) snprintf(rssi, sizeof(rssi), "%d", ap.rssi);
    time_t last;
    struct tm local;
    if (time_sync_last(&last) && localtime_r(&last, &local))
        strftime(last_sync, sizeof(last_sync), "%Y-%m-%d %H:%M:%S", &local);
    char json[1024];
    n = snprintf(json, sizeof(json),
        "{\"firmware\":\"%.31s\",\"idf\":\"%.31s\",\"uptime\":%lld,\"ip\":\"%s\",\"mac\":\"%s\","
        "\"rssi\":%s,\"last_sync\":\"%s\",\"heap\":%lu,\"reset\":\"%s\",%s}",
        app->version, app->idf_ver, (long long)(now / 1000000), ip, mac, rssi, last_sync,
        (unsigned long)esp_get_free_heap_size(), reset_name(), measurements);
    if (n < 0 || n >= sizeof(json)) return ESP_FAIL;
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_sendstr(req, json);
}
