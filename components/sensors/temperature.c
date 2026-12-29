#include "sensors.h"
#include "board_wire.h"

enum { CONVERSION_US = 750000, SAMPLE_PERIOD_US = 2000000, RETRY_US = 10000000 };

static esp_err_t select_sensor(uint8_t command)
{
    esp_err_t err = board_wire_reset();
    if (err != ESP_OK) return err;
    board_wire_write(0xcc); // Skip ROM, numai U12 pe această linie.
    board_wire_write(command);
    return ESP_OK;
}

static esp_err_t read_temperature(int16_t *raw)
{
    if (!board_wire_ready()) return ESP_ERR_TIMEOUT;
    esp_err_t err = select_sensor(0xbe);
    if (err != ESP_OK) return err;
    uint8_t data[9], crc = 0;
    for (unsigned i = 0; i < sizeof(data); ++i) {
        data[i] = board_wire_read();
        crc ^= data[i];
        for (unsigned bit = 0; bit < 8; ++bit) {
            crc = (crc >> 1) ^ ((crc & 1) ? 0x8c : 0);
        }
    }
    if (crc) return ESP_ERR_INVALID_CRC;
    // Un răspuns complet nul trece CRC, dar are configurație imposibilă.
    if ((data[4] & 0x9f) != 0x1f) return ESP_ERR_INVALID_RESPONSE;
    int16_t value = (int16_t)(data[0] | (data[1] << 8));
    unsigned resolution = (data[4] >> 5) & 3;
    value &= ~((1U << (3 - resolution)) - 1);
    if (value < -55 * 16 || value > 125 * 16) return ESP_ERR_INVALID_RESPONSE;
    *raw = value;
    return ESP_OK;
}

bool sensors_poll(temperature_state_t *state, int64_t now_us, sensor_sample_t *sample)
{
    if (now_us < state->next_us) return false;
    sensor_sample_t result = {.timestamp_us = now_us};
    if (!state->initialized) {
        result.error = board_wire_init();
        state->initialized = result.error == ESP_OK;
    }
    if (state->converting) {
        state->converting = false;
        result.error = read_temperature(&result.raw_sixteenths);
        result.valid = result.error == ESP_OK;
    } else if (state->initialized) {
        result.error = select_sensor(0x44);
        if (result.error == ESP_OK) {
            state->converting = true;
            state->next_us = now_us + CONVERSION_US;
            return false;
        }
    }
    // Perioada dintre citiri valide include conversia următoare.
    state->next_us = now_us + (result.valid ? SAMPLE_PERIOD_US - CONVERSION_US : RETRY_US);
    *sample = result;
    return true;
}
