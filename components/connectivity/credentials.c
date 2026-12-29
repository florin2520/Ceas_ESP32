#include "credentials.h"
#include "time_sync.h"
#include <string.h>
#include "nvs.h"
#include "nvs_flash.h"
#include "nvs_sec_provider.h"
#include "esp_efuse.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

static const char *const partition = "wifi_nvs";
static const char *const name_space = "wifi";
typedef struct {
    uint32_t schema;
    wifi_credentials_t station;
} record_t;
static wifi_credentials_t saved;
static bool writable;

// O singură cerere, copiată sub mutex și ștearsă după preluare.
static SemaphoreHandle_t mutex, completed;
static wifi_credentials_t request;
static bool pending, outstanding;
static esp_err_t result;

void credentials_clear(void *ptr, unsigned size)
{
    volatile uint8_t *p = ptr;
    while (size--) *p++ = 0;
}

bool credentials_valid(const wifi_credentials_t *c)
{
    if (!c->ssid_len || c->ssid_len > sizeof(c->ssid) ||
        c->password_len < 8 || c->password_len > 63) return false;
    for (unsigned i = 0; i < c->ssid_len; ++i) {
        if (!c->ssid[i]) return false;
    }
    for (unsigned i = 0; i < c->password_len; ++i) {
        if (c->password[i] < 32 || c->password[i] > 126) return false;
    }
    return true;
}

bool credentials_decode(wifi_credentials_t *draft, const uint8_t *body, unsigned len)
{
    if (len < 2 || len != 2U + body[0] + body[1] ||
        body[0] > sizeof(draft->ssid) || body[1] > sizeof(draft->password)) return false;
    draft->ssid_len = body[0];
    draft->password_len = body[1];
    memcpy(draft->ssid, body + 2, draft->ssid_len);
    memcpy(draft->password, body + 2 + draft->ssid_len, draft->password_len);
    return credentials_valid(draft);
}

static esp_err_t secure_init(void)
{
    // Alegem numai o cheie HMAC_UP existentă și identificabilă fără ambiguitate.
    unsigned count = 0;
    nvs_sec_config_hmac_t config = {0};
    for (unsigned i = 0; i < 6; ++i) {
        if (esp_efuse_get_key_purpose(EFUSE_BLK_KEY0 + i) == ESP_EFUSE_KEY_PURPOSE_HMAC_UP) {
            config.hmac_key_id = i;
            ++count;
        }
    }
    if (count != 1) return ESP_ERR_INVALID_STATE;
    const esp_efuse_block_t block = EFUSE_BLK_KEY0 + config.hmac_key_id;
    if (!esp_efuse_get_key_dis_read(block) || !esp_efuse_get_key_dis_write(block))
        return ESP_ERR_INVALID_STATE;
    nvs_sec_scheme_t *scheme = NULL;
    esp_err_t err = nvs_sec_provider_register_hmac(&config, &scheme);
    if (err != ESP_OK) return err;
    nvs_sec_cfg_t keys = {0};
    err = nvs_flash_read_security_cfg_v2(scheme, &keys);
    if (err == ESP_OK) err = nvs_flash_secure_init_partition(partition, &keys);
    credentials_clear(&keys, sizeof(keys));
    return err;
}

esp_err_t credentials_load(wifi_profile_t *profile)
{
    *profile = (wifi_profile_t){0};
    esp_err_t err = secure_init();
    if (err != ESP_OK) return err;
    nvs_handle_t handle;
    err = nvs_open_from_partition(partition, name_space, NVS_READONLY, &handle);
    if (err != ESP_OK) return err;
    size_t size = sizeof(profile->ap_password);
    err = nvs_get_str(handle, "ap_pass", profile->ap_password, &size);
    if (err == ESP_OK) {
        if (size < 17 || size > 64) err = ESP_ERR_INVALID_ARG;
        for (size_t i = 0; err == ESP_OK && i + 1 < size; ++i) {
            if (profile->ap_password[i] < 32 || profile->ap_password[i] > 126) err = ESP_ERR_INVALID_ARG;
        }
    }
    if (err == ESP_OK) {
        record_t record = {0};
        size = sizeof(record);
        err = nvs_get_blob(handle, "station", &record, &size);
        if (err == ESP_ERR_NVS_NOT_FOUND) err = ESP_OK;
        else if (err == ESP_OK) {
            if (size != sizeof(record) || record.schema != 1 ||
                !credentials_valid(&record.station)) err = ESP_ERR_INVALID_VERSION;
            else profile->station = record.station;
        }
        credentials_clear(&record, sizeof(record));
    }
    nvs_close(handle);
    if (err == ESP_OK) {
        mutex = xSemaphoreCreateMutex();
        completed = xSemaphoreCreateBinary();
        if (!mutex || !completed) return ESP_ERR_NO_MEM;
        saved = profile->station;
        writable = true;
    }
    return err;
}

static esp_err_t write_station(const wifi_credentials_t *draft)
{
    if (!writable || draft->revision != saved.revision || draft->revision == UINT32_MAX)
        return ESP_ERR_INVALID_STATE;
    if (!credentials_valid(draft)) return ESP_ERR_INVALID_ARG;
    record_t record = {.schema = 1, .station = *draft};
    ++record.station.revision;
    nvs_handle_t handle;
    esp_err_t err = nvs_open_from_partition(partition, name_space, NVS_READWRITE, &handle);
    if (err == ESP_OK) {
        err = nvs_set_blob(handle, "station", &record, sizeof(record));
        if (err == ESP_OK) err = nvs_commit(handle);
        nvs_close(handle);
        if (err == ESP_OK) saved = record.station;
        else {
            // Unele erori NVS pot apărea după scriere, înainte de confirmare.
            writable = false;
            err = ESP_ERR_INVALID_RESPONSE;
        }
    }
    credentials_clear(&record, sizeof(record));
    return err;
}

esp_err_t credentials_save(const wifi_credentials_t *draft)
{
    if (!mutex || xSemaphoreTake(mutex, pdMS_TO_TICKS(100)) != pdTRUE)
        return ESP_ERR_INVALID_STATE;
    if (outstanding) {
        xSemaphoreGive(mutex);
        return ESP_ERR_INVALID_STATE;
    }
    request = *draft;
    outstanding = pending = true;
    xSemaphoreGive(mutex);
    // Operația este finită și rezultatul nu poate fi abandonat în timpul commit-ului.
    // HTTP rulează în sarcina proprie. Controlul ceasului și I/O continuă.
    if (xSemaphoreTake(completed, pdMS_TO_TICKS(10000)) != pdTRUE)
        return ESP_ERR_TIMEOUT;
    xSemaphoreTake(mutex, portMAX_DELAY);
    outstanding = false;
    esp_err_t err = result;
    xSemaphoreGive(mutex);
    return err;
}

void credentials_process(void)
{
    if (!mutex || xSemaphoreTake(mutex, 0) != pdTRUE) return;
    if (!pending) {
        xSemaphoreGive(mutex);
        return;
    }
    wifi_credentials_t draft = request;
    credentials_clear(&request, sizeof(request));
    pending = false;
    xSemaphoreGive(mutex);
    esp_err_t err = write_station(&draft);
    credentials_clear(&draft, sizeof(draft));
    xSemaphoreTake(mutex, portMAX_DELAY);
    result = err;
    xSemaphoreGive(mutex);
    xSemaphoreGive(completed);
}

esp_err_t connectivity_start(esp_err_t *local_config_error)
{
    time_sync_init();
    network_settings_t network;
    esp_err_t net_err = network_store_load(&network);
    if (net_err != ESP_OK) ESP_LOGW("network", "Setari IPv4 (%s)", esp_err_to_name(net_err));
    wifi_profile_t profile;
    esp_err_t err = credentials_load(&profile);
    if (err == ESP_OK) err = portal_start(&profile, &network);
    if (local_config_error) *local_config_error = net_err != ESP_OK ? net_err : err;
    credentials_clear(&profile, sizeof(profile));
    return err;
}

void connectivity_storage_poll(void)
{
    credentials_process();
    network_store_poll();
}
