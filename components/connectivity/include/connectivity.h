#pragma once
#include "esp_err.h"
#include <stdbool.h>
#include <time.h>
#include "settings.h"

// Inițializare și procesare NVS numai din storage_task.
esp_err_t connectivity_start(esp_err_t *local_config_error);
void connectivity_storage_poll(void);
esp_err_t connectivity_driver_status(void);
void connectivity_set_maintenance_blocked(bool blocked);
bool connectivity_maintenance_blocked(void);
void connectivity_clock_publish(const settings_t *active, bool writable);
bool connectivity_clock_take(settings_t *draft, bool *reset);
// P11, exclusiv în storage_task. Marcajul este consumat înainte de pornirea rețelei.
esp_err_t connectivity_reset_prepare(const settings_store_t *store, uint32_t revision);
esp_err_t connectivity_reset_resume(settings_store_t *store, const char *name);
void connectivity_clock_complete(const settings_t *active, bool writable, esp_err_t error);

// Comandă neblocantă din control_task.
void connectivity_request_setup(void);

// Parametru P09 și copie neblocantă a orei deja sincronizate.
void connectivity_set_ntp_interval(unsigned minutes);
bool connectivity_time_snapshot(struct tm *local, bool *connected);
