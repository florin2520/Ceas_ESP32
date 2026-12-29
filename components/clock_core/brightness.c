#include "clock_core.h"

const brightness_limits_t brightness_defaults = {0, 15, 2, 50};

// Ambele curbe păstrează reperul măsurat în cameră. Cifrele ating maximul mai devreme.
enum { LOW = 64, DIM = 164, ROOM = 364, DIGIT_HIGH = 2048, HIGH = 4031, SCALE = 1000 };
enum { DIM_LEVEL = 200, DIGIT_ROOM = 945, SEPARATOR_ROOM = 600 };

static unsigned light_scale(unsigned adc, unsigned high, unsigned room_level)
{
    if (adc <= LOW) return 0;
    if (adc >= high) return SCALE;
    // Până la nivelul 3 al cifrelor păstrăm răspunsul anterior în penumbră.
    if (adc <= DIM) {
        return (adc - LOW) * DIM_LEVEL / (DIM - LOW);
    }
    if (adc <= ROOM) {
        return DIM_LEVEL + ((adc - DIM) * (room_level - DIM_LEVEL) +
                            (ROOM - DIM) / 2) / (ROOM - DIM);
    }
    return room_level + ((adc - ROOM) * (SCALE - room_level) +
                         (high - ROOM) / 2) / (high - ROOM);
}

bool clock_core_set_light(clock_core_t *core, uint16_t filtered, brightness_limits_t limits)
{
    if (filtered > 4095 || limits.digit_min > limits.digit_max || limits.digit_max > 15 ||
        limits.separator_min < 2 || limits.separator_min > limits.separator_max ||
        limits.separator_max > 100) return false;

    // R22 ridică tensiunea la lumină. Ignorăm fluctuațiile mici în jurul ultimei
    // valori acceptate. Capetele curbei rămân accesibile și la variații lente.
    const int hysteresis = filtered <= ROOM || core->light_anchor <= ROOM ? 12 : 32;
    int delta = (int)filtered - core->light_anchor;
    if (!core->light_known || delta >= hysteresis || delta <= -hysteresis ||
        filtered <= LOW || filtered >= HIGH) {
        core->light_anchor = filtered;
        core->light_known = true;
    }
    const unsigned adc = core->light_anchor;
    const unsigned digit_level = light_scale(adc, DIGIT_HIGH, DIGIT_ROOM);
    const unsigned x = light_scale(adc, HIGH, SEPARATOR_ROOM);
    const unsigned digits = limits.digit_min +
        ((limits.digit_max - limits.digit_min) * digit_level + SCALE / 2) / SCALE;
    const unsigned square = SCALE * SCALE;
    core->separator_on = limits.separator_min +
        ((limits.separator_max - limits.separator_min) * x * x + square / 2) / square;
    if (core->frame.brightness != digits) {
        core->frame.brightness = digits;
        core->pending = true;
    }
    return true;
}
