#pragma once

#include "esp_err.h"
#include <stdbool.h>

// Se apelează la începutul app_main(), înaintea inițializărilor lente.
esp_err_t board_init(void);
esp_err_t board_buzzer_set(bool on);

int board_separator_pin(void);
esp_err_t board_buttons_init(void);
void board_buttons_read(bool *sw1, bool *sw2);
