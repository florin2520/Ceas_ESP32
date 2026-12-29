#include "settings.h"
#include "nvs.h"
#include "nvs_flash.h"
#include <string.h>

enum { SCHEMA_VERSION = 3 };
typedef struct {
    uint32_t schema;
    settings_t settings;
    alarm_occurrence_t last_alarm;
} stored_settings_t;

typedef struct {
    uint32_t schema;
    uint32_t revision;
    int16_t value[22];
} legacy_settings_t;

typedef struct {
    legacy_settings_t config;
    alarm_occurrence_t last_alarm;
} legacy_record_t;

_Static_assert(sizeof(legacy_settings_t) == 52, "Format NVS v1");
_Static_assert(sizeof(legacy_record_t) == 60, "Format NVS v2");
_Static_assert(sizeof(stored_settings_t) == 64, "Format NVS v3");

static esp_err_t read_legacy(nvs_handle_t handle, stored_settings_t *blob)
{
    legacy_record_t old = {0};
    size_t size = sizeof(old);
    esp_err_t err = nvs_get_blob(handle, "config_v2", &old, &size);
    bool v1 = err == ESP_ERR_NVS_NOT_FOUND;
    if (v1) {
        size = sizeof(old.config);
        err = nvs_get_blob(handle, "config", &old.config, &size);
    }
    if (err != ESP_OK) return err;
    if (size != (v1 ? sizeof(old.config) : sizeof(old)) || old.config.schema != (v1 ? 1 : 2))
        return ESP_ERR_INVALID_VERSION;
    // P22 implicit păstrează ritmul clasic pentru ambele formate vechi.
    *blob = (stored_settings_t){.schema = SCHEMA_VERSION, .last_alarm = old.last_alarm};
    blob->settings.revision = old.config.revision;
    memcpy(blob->settings.value, old.config.value, sizeof(old.config.value));
    return ESP_OK;
}

esp_err_t settings_store_load(settings_store_t *store, const char *name)
{
    *store = (settings_store_t){0};
    settings_defaults(&store->active);
    esp_err_t err = nvs_flash_init();
    if (err != ESP_OK) return err;
    nvs_handle_t handle;
    err = nvs_open(name, NVS_READONLY, &handle);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        store->writable = true;
        return ESP_OK;
    }
    if (err != ESP_OK) return err;
    stored_settings_t blob;
    size_t size = sizeof(blob);
    err = nvs_get_blob(handle, "config_v3", &blob, &size);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        err = read_legacy(handle, &blob);
        size = sizeof(blob);
    }
    nvs_close(handle);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        store->writable = true;
        return ESP_OK;
    }
    if (err != ESP_OK) return err;
    if (size != sizeof(blob) || blob.schema != SCHEMA_VERSION ||
        !settings_valid(&blob.settings) || blob.last_alarm.reserved ||
        blob.last_alarm.minute > 1439 ||
        (!blob.last_alarm.day && blob.last_alarm.minute)) return ESP_ERR_INVALID_VERSION;
    store->active = blob.settings;
    store->last_alarm = blob.last_alarm;
    store->writable = true;
    return ESP_OK;
}

static esp_err_t write_record(settings_store_t *store, const char *name, const stored_settings_t *blob)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open(name, NVS_READWRITE, &handle);
    if (err != ESP_OK) return err;
    err = nvs_set_blob(handle, "config_v3", blob, sizeof(*blob));
    if (err == ESP_OK) err = nvs_commit(handle);
    nvs_close(handle);
    if (err == ESP_OK) {
        store->active = blob->settings;
        store->last_alarm = blob->last_alarm;
    }
    else store->writable = false;
    return err;
}

esp_err_t settings_store_save(settings_store_t *store, const char *name,
                              const settings_t *draft)
{
    if (!store->writable) return ESP_ERR_INVALID_STATE;
    if (!settings_valid(draft)) return ESP_ERR_INVALID_ARG;
    if (draft->revision != store->active.revision ||
        draft->revision == UINT32_MAX) return ESP_ERR_INVALID_STATE;
    stored_settings_t blob = {.schema = SCHEMA_VERSION, .settings = *draft};
    ++blob.settings.revision;
    if (settings_same_alarm(&store->active, draft)) blob.last_alarm = store->last_alarm;
    return write_record(store, name, &blob);
}

esp_err_t settings_store_mark_alarm(settings_store_t *store, const char *name,
                                    const settings_t *program, alarm_occurrence_t occurrence)
{
    if (!store->writable || !settings_same_alarm(&store->active, program))
        return ESP_ERR_INVALID_STATE;
    if (!occurrence.day || occurrence.minute > 1439 || occurrence.reserved)
        return ESP_ERR_INVALID_ARG;
    stored_settings_t blob = {
        .schema = SCHEMA_VERSION, .settings = store->active, .last_alarm = occurrence,
    };
    return write_record(store, name, &blob);
}

esp_err_t settings_store_disable_alarm(settings_store_t *store, const char *name,
                                       const settings_t *program)
{
    if (!settings_same_alarm(&store->active, program) || store->active.value[14] != 1)
        return ESP_ERR_INVALID_STATE;
    settings_t draft = store->active;
    draft.value[14] = 0;
    return settings_store_save(store, name, &draft);
}
