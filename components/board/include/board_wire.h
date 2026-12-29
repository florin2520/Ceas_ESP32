#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

esp_err_t board_wire_init(void);
esp_err_t board_wire_reset(void);
void board_wire_write(uint8_t value);
uint8_t board_wire_read(void);
bool board_wire_ready(void);
