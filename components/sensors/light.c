#include "sensors.h"
#include "board_light.h"

bool light_poll(light_state_t *state, int64_t now_us, light_sample_t *sample)
{
    if (now_us < state->next_us) return false;
    state->next_us = !state->next_us || now_us - state->next_us >= 100000
                     ? now_us + 100000 : state->next_us + 100000;
    int raw = 0;
    sample->timestamp_us = now_us;
    sample->error = board_light_read(&raw);
    if (sample->error == ESP_OK && (raw < 0 || raw > 4095)) {
        sample->error = ESP_ERR_INVALID_RESPONSE;
    }
    if (sample->error != ESP_OK) {
        // Nu diluăm media cu zerouri și nu reutilizăm probe vechi la revenire.
        state->sum = state->count = state->index = 0;
        sample->raw = sample->filtered = 0;
        return true;
    }
    if (state->count == LIGHT_WINDOW) {
        state->sum -= state->history[state->index];
    } else {
        ++state->count;
    }
    state->history[state->index] = raw;
    state->index = (state->index + 1) % LIGHT_WINDOW;
    state->sum += raw;
    sample->raw = raw;
    sample->filtered = (state->sum + state->count / 2) / state->count;
    return true;
}
