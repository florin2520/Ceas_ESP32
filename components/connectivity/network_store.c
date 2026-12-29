#include "network_config.h"
#include "connectivity.h"
#include "nvs.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

typedef struct {
    uint32_t schema;
    network_settings_t settings;
} network_record_t;
static QueueHandle_t jobs, results;
static network_settings_t saved;
static bool writable;

static esp_err_t read_network(network_settings_t *s)
{
    network_defaults(s);
    nvs_handle_t handle;
    esp_err_t err = nvs_open("clock_network", NVS_READONLY, &handle);
    if (err == ESP_OK) {
        network_record_t record;
        size_t size = sizeof(record);
        err = nvs_get_blob(handle, "config_v2", &record, &size);
        if (err == ESP_ERR_NVS_NOT_FOUND) {
            // Structura v1 a fost deja salvată pe placă în T4.05.
            uint8_t old[92];
            size = sizeof(old);
            err = nvs_get_blob(handle, "config", &old, &size);
            if (err == ESP_OK && !network_import_v1(s, old, size))
                err = ESP_ERR_INVALID_VERSION;
        } else if (err == ESP_OK) {
            if (size != sizeof(record) || record.schema != 2 || !network_valid(&record.settings))
                err = ESP_ERR_INVALID_VERSION;
            else *s = record.settings;
        }
        nvs_close(handle);
    }
    if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
        network_defaults(s);
        return err;
    }
    return ESP_OK;
}

esp_err_t network_store_load(network_settings_t *s)
{
    esp_err_t err = read_network(s);
    if (err != ESP_OK) return err;
    jobs = xQueueCreate(1, sizeof(network_settings_t));
    results = xQueueCreate(1, sizeof(esp_err_t));
    if (!jobs || !results) {
        if (jobs) vQueueDelete(jobs);
        if (results) vQueueDelete(results);
        jobs = results = NULL;
        return ESP_ERR_NO_MEM;
    }
    writable = true;
    saved = *s;
    return ESP_OK;
}

static esp_err_t write_network(const network_settings_t *s)
{
    network_record_t record = {.schema = 2, .settings = *s};
    nvs_handle_t handle;
    esp_err_t err = nvs_open("clock_network", NVS_READWRITE, &handle);
    if (err != ESP_OK) return err;
    err = nvs_set_blob(handle, "config_v2", &record, sizeof(record));
    if (err == ESP_OK) err = nvs_commit(handle);
    nvs_close(handle);
    return err;
}

static esp_err_t store_network(const network_settings_t *s)
{
    if (!writable || s->revision != saved.revision || s->revision == UINT32_MAX)
        return ESP_ERR_INVALID_STATE;
    if (!network_valid(s)) return ESP_ERR_INVALID_ARG;
    network_settings_t next = *s;
    ++next.revision;
    esp_err_t err = write_network(&next);
    if (err == ESP_OK) saved = next;
    else {
        writable = false;
        err = ESP_ERR_INVALID_RESPONSE;
    }
    return err;
}

// O singură cheie NVS fixează reviziile țintă. După o întrerupere, o scriere
// deja finalizată nu se repetă. Partiția credențialelor rămâne separată.
esp_err_t connectivity_reset_prepare(const settings_store_t *store, uint32_t revision)
{
    if (!store->writable || !writable || revision != store->active.revision ||
        revision == UINT32_MAX || saved.revision == UINT32_MAX)
        return ESP_ERR_INVALID_STATE;
    const uint64_t target = ((uint64_t)(saved.revision + 1) << 32) | (revision + 1);
    nvs_handle_t handle;
    esp_err_t err = nvs_open("clock_network", NVS_READWRITE, &handle);
    if (err != ESP_OK) return err;
    err = nvs_set_u64(handle, "reset_pending", target);
    if (err == ESP_OK) err = nvs_commit(handle);
    nvs_close(handle);
    return err;
}

esp_err_t connectivity_reset_resume(settings_store_t *store, const char *name)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open("clock_network", NVS_READONLY, &handle);
    if (err == ESP_ERR_NVS_NOT_FOUND) return ESP_OK;
    if (err != ESP_OK) return err;
    uint64_t target;
    err = nvs_get_u64(handle, "reset_pending", &target);
    nvs_close(handle);
    if (err == ESP_ERR_NVS_NOT_FOUND) return ESP_OK;
    if (err != ESP_OK) return err;
    const uint32_t clock_rev = target, network_rev = target >> 32;
    network_settings_t network;
    err = read_network(&network);
    if (err != ESP_OK) return err;
    if (!clock_rev || !network_rev ||
        (store->active.revision != clock_rev && store->active.revision != clock_rev - 1) ||
        (network.revision != network_rev && network.revision != network_rev - 1))
        return ESP_ERR_INVALID_STATE;
    if (store->active.revision != clock_rev) {
        settings_t defaults;
        settings_defaults(&defaults);
        defaults.revision = store->active.revision;
        store->last_alarm = (alarm_occurrence_t){0};
        err = settings_store_save(store, name, &defaults);
        if (err != ESP_OK) return err;
    }
    if (network.revision != network_rev) {
        network_defaults(&network);
        network.revision = network_rev;
        err = write_network(&network);
        if (err != ESP_OK) return err;
    }
    err = nvs_open("clock_network", NVS_READWRITE, &handle);
    if (err != ESP_OK) return err;
    err = nvs_erase_key(handle, "reset_pending");
    if (err == ESP_OK) err = nvs_commit(handle);
    nvs_close(handle);
    return err;
}

esp_err_t network_store_save(const network_settings_t *s)
{
    if (!jobs || xQueueSend(jobs, s, 0) != pdTRUE) return ESP_ERR_INVALID_STATE;
    esp_err_t err;
    if (xQueueReceive(results, &err, pdMS_TO_TICKS(10000)) != pdTRUE)
        return ESP_ERR_TIMEOUT;
    return err;
}

void network_store_poll(void)
{
    network_settings_t s;
    if (jobs && xQueueReceive(jobs, &s, 0) == pdTRUE) {
        esp_err_t err = store_network(&s);
        xQueueSend(results, &err, 0);
    }
}
