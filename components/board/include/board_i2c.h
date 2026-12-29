#pragma once

#include "driver/i2c_master.h"

// Activează OE înainte de a crea magistrala de afișaj. Apelantul deține magistrala.
esp_err_t board_display_bus_open(i2c_master_bus_handle_t *bus);
