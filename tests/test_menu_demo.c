// QEMU nu modelează ADC și perifericele externe ale plăcii.
#include "sensors.h"
#include "clock_io.h"

esp_err_t __wrap_board_light_read(int *raw)
{
    *raw = 364;
    return ESP_OK;
}

bool __wrap_sensors_poll(temperature_state_t *state, int64_t now, sensor_sample_t *sample)
{
    return false;
}

void __wrap_clock_io_poll_display(int64_t now, const clock_io_t *io)
{
}

void __wrap_board_buttons_read(bool *sw1, bool *sw2)
{
    *sw1 = *sw2 = false;
}
