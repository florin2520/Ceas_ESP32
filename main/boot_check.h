#pragma once
#include "esp_err.h"
#include <stdbool.h>

enum {
    BOOT_SETTINGS = 1U << 0, BOOT_STORAGE = 1U << 1, BOOT_CONTROL = 1U << 2,
    BOOT_IO = 1U << 3, BOOT_SENSOR = 1U << 4, BOOT_BUTTONS = 1U << 5,
    BOOT_OTA_CHANNEL = 1U << 6, BOOT_NETWORK = 1U << 7,
};

// Se apelează după punerea buzzerului în repaus.
void boot_check_begin(void);
bool boot_check_in_progress(void);
void boot_check_report(unsigned check, esp_err_t error);
void boot_check_finish(esp_err_t startup_error);
