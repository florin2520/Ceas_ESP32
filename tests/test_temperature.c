#include <assert.h>
#include <stdio.h>
#include "board_wire.h"
#include "sensors.h"
void check_light(void);
#include "clock_core.h"
#include <string.h>

static void check_format(void)
{
    static const struct {
        int16_t raw, offset;
        uint8_t expected[4];
    } cases[] = {
        {56, 0, {0, 0x66, 0x63, 0x39}},          // 3,5
        {-56, 0, {0x40, 0x66, 0x63, 0x39}},     // −3,5
        {0, -4, {0, 0x3f, 0x63, 0x39}},         // −0,4
        {-144, -6, {0x40, 6, 0x3f, 0x39}},      // −9,6
        {-144, -4, {0x40, 0x6f, 0x63, 0x39}},   // −9,4
        {376, -1, {0x5b, 0x4f, 0x63, 0x39}},    // 23,5 − 0,1
        {376, 0, {0x5b, 0x66, 0x63, 0x39}},
        {151, 1, {6, 0x3f, 0x63, 0x39}},        // 9,4375 + 0,1
        {1592, -1, {0x6f, 0x6f, 0x63, 0x39}},
        {1592, 0, {6, 0x3f, 0x3f, 0x63}},       // 99,5 → 100°
        {2000, 0, {6, 0x5b, 0x6d, 0x63}},       // 125°
    };
    clock_core_t core;
    clock_core_init(&core);
    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        clock_core_set_temperature(&core, true, cases[i].raw, cases[i].offset);
        assert(!memcmp(core.temperature, cases[i].expected, 4));
        assert(!core.pending);
    }
    clock_core_set_temperature(&core, false, 376, 0);
    assert(!memcmp(core.temperature, (uint8_t[]){0, 0x79, 0x50, 0x50}, 4));
    puts("SIM T2.03 OK");
}

static uint8_t bytes[] = {0x91, 1, 75, 70, 127, 255, 12, 16, 112};
static unsigned pos, writes;
static bool missing, busy;

esp_err_t __wrap_board_wire_init(void) { return ESP_OK; }
esp_err_t __wrap_board_wire_reset(void)
{
    pos = writes = 0;
    return missing ? ESP_ERR_NOT_FOUND : ESP_OK;
}
void __wrap_board_wire_write(uint8_t value)
{
    assert(writes < 2);
    if (!writes) assert(value == 0xcc);
    else assert(value == 0x44 || value == 0xbe);
    ++writes;
}
bool __wrap_board_wire_ready(void) { return !busy; }
uint8_t __wrap_board_wire_read(void)
{
    assert(writes == 2 && pos < 9);
    return bytes[pos++];
}

bool __real_sensors_poll(temperature_state_t *, int64_t, sensor_sample_t *);

static void check_conversion(temperature_state_t *s, esp_err_t expected, int raw)
{
    sensor_sample_t sample;
    const int64_t t = s->next_us;
    assert(!__real_sensors_poll(s, t, &sample));
    assert(s->converting && writes == 2 && !pos);
    assert(!__real_sensors_poll(s, t + 749999, &sample));
    assert(__real_sensors_poll(s, t + 750000, &sample));
    assert(sample.valid == (expected == ESP_OK) && sample.error == expected);
    assert(sample.timestamp_us == t + 750000 && sample.raw_sixteenths == raw);
    assert(!s->converting);
    assert(s->next_us == sample.timestamp_us + (sample.valid ? 1250000 : 10000000));
    assert(!__real_sensors_poll(s, s->next_us - 1, &sample));
}

bool __wrap_sensors_poll(temperature_state_t *state, int64_t now, sensor_sample_t *sample)
{
    static bool tested;
    if (!tested) {
        check_format();
        check_light();
        temperature_state_t s = {0};
        check_conversion(&s, ESP_OK, 401);
        check_conversion(&s, ESP_OK, 401);
        assert(s.next_us == 4000000);
        bytes[8] ^= 1;
        check_conversion(&s, ESP_ERR_INVALID_CRC, 0);
        busy = true;
        check_conversion(&s, ESP_ERR_TIMEOUT, 0);
        busy = false;
        missing = true;
        sensor_sample_t simulated;
        for (int i = 0; i < 3; ++i) {
            int64_t t = s.next_us;
            assert(!__real_sensors_poll(&s, t - 1, &simulated));
            assert(__real_sensors_poll(&s, t, &simulated));
            assert(!simulated.valid && simulated.error == ESP_ERR_NOT_FOUND);
            assert(s.next_us == t + 10000000);
        }
        missing = false;
        bytes[0] = 0x5e;
        bytes[1] = 0xff;
        bytes[8] = 106;
        check_conversion(&s, ESP_OK, -162);
        tested = true;
        puts("SIM T2.01 OK");
    }
    return __real_sensors_poll(state, now, sample);
}
