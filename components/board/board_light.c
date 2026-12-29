#include "board_light.h"
#include "board_pins.h"
#include "esp_adc/adc_oneshot.h"

// ADC1 aparține exclusiv lui sensor_task pe durata aplicației.
esp_err_t board_light_read(int *raw)
{
    static adc_oneshot_unit_handle_t adc;
    static adc_channel_t channel;
    static bool configured;
    if (!adc) {
        adc_unit_t unit;
        esp_err_t err = adc_oneshot_io_to_channel(BOARD_LIGHT_GPIO, &unit, &channel);
        if (err != ESP_OK) return err;
        if (unit != ADC_UNIT_1 || channel != ADC_CHANNEL_0) return ESP_ERR_INVALID_STATE;
        const adc_oneshot_unit_init_cfg_t config = {.unit_id = unit};
        err = adc_oneshot_new_unit(&config, &adc);
        if (err != ESP_OK) return err;
    }
    if (!configured) {
        const adc_oneshot_chan_cfg_t config = {
            .atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_12,
        };
        esp_err_t err = adc_oneshot_config_channel(adc, channel, &config);
        if (err != ESP_OK) return err;
        configured = true;
    }
    return adc_oneshot_read(adc, channel, raw);
}
