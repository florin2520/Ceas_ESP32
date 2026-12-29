#pragma once

#include "esp_err.h"

// Se apelează o singură dată din app_main(), după inițializarea plăcii.
esp_err_t clock_tasks_start(void);
