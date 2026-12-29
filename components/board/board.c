#include "board.h"
#include "board_i2c.h"
#include "board_pins.h"
#include "driver/gpio.h"

esp_err_t board_buttons_init(void)
{
    const gpio_config_t inputs = {
        .pin_bit_mask = (1ULL << BOARD_SW1_GPIO) | (1ULL << BOARD_SW2_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    return gpio_config(&inputs);
}

void board_buttons_read(bool *sw1, bool *sw2)
{
    *sw1 = gpio_get_level(BOARD_SW1_GPIO) == 0;
    *sw2 = gpio_get_level(BOARD_SW2_GPIO) == 0;
}

int board_separator_pin(void)
{
    return BOARD_SEPARATOR_GPIO;
}

static esp_err_t configure_output(gpio_num_t pin, uint32_t level)
{
    // Preîncărcăm nivelul înainte de activarea ieșirii.
    const esp_err_t err = gpio_set_level(pin, level);
    if (err != ESP_OK) {
        return err;
    }

    const gpio_config_t output = {
        .pin_bit_mask = 1ULL << pin,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    return gpio_config(&output);
}

esp_err_t board_init(void)
{
    // R13 trage poarta lui Q2 în sus. Prima operație trebuie să pună BZ1 în repaus.
    return configure_output(BOARD_BUZZER_GPIO, 0);
}

esp_err_t board_buzzer_set(bool on)
{
    return gpio_set_level(BOARD_BUZZER_GPIO, on ? 1 : 0);
}

esp_err_t board_display_bus_open(i2c_master_bus_handle_t *bus)
{
    if (bus == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    // R30 ține OE jos la resetare. U10 trebuie activat înainte de SDA și SCL.
    const esp_err_t err = configure_output(BOARD_DISPLAY_OE_GPIO, 1);
    if (err != ESP_OK) {
        return err;
    }

    const i2c_master_bus_config_t config = {
        .i2c_port = 0,
        .sda_io_num = BOARD_I2C_SDA_GPIO,
        .scl_io_num = BOARD_I2C_SCL_GPIO,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        // TXS0102 are rezistențe interne de polarizare când OE este activ.
        .flags.enable_internal_pullup = false,
    };
    return i2c_new_master_bus(&config, bus);
}
