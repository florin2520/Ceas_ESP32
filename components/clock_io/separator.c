#include "clock_io.h"
#include "esp_log.h"
#include "board.h"
#include "driver/ledc.h"

static esp_err_t start_separator(void)
{
    const ledc_timer_config_t timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE, .timer_num = LEDC_TIMER_0,
        .duty_resolution = LEDC_TIMER_10_BIT, .freq_hz = 2000, .clk_cfg = LEDC_AUTO_CLK,
    };
    esp_err_t err = ledc_timer_config(&timer);
    if (err != ESP_OK) return err;
    const ledc_channel_config_t channel = {
        .gpio_num = board_separator_pin(), .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0, .timer_sel = LEDC_TIMER_0, .duty = 0,
    };
    return ledc_channel_config(&channel);
}

void clock_io_separator(uint8_t pct)
{
    if (pct > 100) return;
    static bool started, failed;
    static uint8_t previous;
    if (!started && !failed) {
        esp_err_t err = start_separator();
        started = err == ESP_OK;
        failed = !started;
        if (failed) ESP_LOGE("separator", "LEDC indisponibil (%s)", esp_err_to_name(err));
    }
    if (started && !failed && pct != previous) {
        const unsigned duty = (1024U * pct + 50) / 100;
        // Numai io_task comandă canalul. Cele două apeluri nu cer serviciul fade.
        esp_err_t err = ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, duty);
        if (err == ESP_OK) {
            err = ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
        }
        if (err != ESP_OK) {
            failed = true;
            esp_err_t stop = ledc_stop(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0);
            ESP_LOGE("separator", "PWM %s, oprire %s", esp_err_to_name(err), esp_err_to_name(stop));
        }
        previous = pct;
    }
}
