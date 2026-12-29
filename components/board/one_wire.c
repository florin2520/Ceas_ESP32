#include "board_wire.h"
#include "board_pins.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"

static portMUX_TYPE timing = portMUX_INITIALIZER_UNLOCKED;

esp_err_t board_wire_init(void)
{
    // Latch la 1 înainte de activare. Numai R29 ridică linia TEMP.
    esp_err_t err = gpio_set_level(BOARD_TEMP_GPIO, 1);
    if (err != ESP_OK) return err;
    const gpio_config_t cfg = {
        .pin_bit_mask = 1ULL << BOARD_TEMP_GPIO,
        .mode = GPIO_MODE_INPUT_OUTPUT_OD,
    };
    return gpio_config(&cfg);
}

esp_err_t board_wire_reset(void)
{
    if (!gpio_get_level(BOARD_TEMP_GPIO)) return ESP_ERR_INVALID_STATE;
    gpio_set_level(BOARD_TEMP_GPIO, 0);
    esp_rom_delay_us(500);
    portENTER_CRITICAL(&timing);
    gpio_set_level(BOARD_TEMP_GPIO, 1);
    esp_rom_delay_us(70);
    bool present = !gpio_get_level(BOARD_TEMP_GPIO);
    portEXIT_CRITICAL(&timing);
    esp_rom_delay_us(420);
    if (!gpio_get_level(BOARD_TEMP_GPIO)) return ESP_ERR_INVALID_STATE;
    return present ? ESP_OK : ESP_ERR_NOT_FOUND;
}

// Protejăm doar intervalul sensibil al unui bit, nu întreaga tranzacție.
static bool slot(bool one, bool read)
{
    portENTER_CRITICAL(&timing);
    gpio_set_level(BOARD_TEMP_GPIO, 0);
    esp_rom_delay_us(one ? 3 : 65);
    gpio_set_level(BOARD_TEMP_GPIO, 1);
    if (read) esp_rom_delay_us(9);
    bool bit = read && gpio_get_level(BOARD_TEMP_GPIO);
    portEXIT_CRITICAL(&timing);
    esp_rom_delay_us(read ? 58 : (one ? 67 : 5));
    return bit;
}

void board_wire_write(uint8_t value)
{
    for (unsigned i = 0; i < 8; ++i) {
        slot(value & 1, false);
        value >>= 1;
    }
}

bool board_wire_ready(void)
{
    return slot(true, true);
}

uint8_t board_wire_read(void)
{
    uint8_t value = 0;
    for (unsigned i = 0; i < 8; ++i) {
        if (board_wire_ready()) value |= 1U << i;
    }
    return value;
}
