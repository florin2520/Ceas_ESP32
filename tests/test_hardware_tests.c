#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "hardware_test.h"
#include "test_session.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static void check_patterns(void)
{
    output_frame_t frame = {.brightness = 5, .separator_pct = 20};
    unsigned step;
    assert(hardware_test_frame(TEST_ALL, 1000000, 1000000, 50, &frame, &step));
    assert(frame.segments[0] == 0xff && frame.segments[3] == 0xff && !frame.separator_pct);
    for (unsigned i = 0; i < 8; ++i) {
        assert(hardware_test_frame(TEST_SEGMENTS, 1000000, (i + 1) * 1000000, 50, &frame, &step));
        assert(step == i && frame.segments[2] == (1U << i));
    }
    for (unsigned i = 0; i < 4; ++i) {
        assert(hardware_test_frame(TEST_DIGITS, 1000000, (i + 1) * 1000000, 50, &frame, &step));
        for (unsigned j = 0; j < 4; ++j) assert(frame.segments[j] == (j == i ? 0xff : 0));
    }
    extern const uint8_t clock_digits[10];
    for (unsigned i = 0; i < 10; ++i) {
        assert(hardware_test_frame(TEST_NUMBERS, 1000000, (i + 1) * 1000000, 50, &frame, &step));
        assert(frame.segments[0] == clock_digits[i] && frame.segments[3] == clock_digits[i]);
    }
    for (unsigned i = 0; i < 6; ++i) {
        assert(hardware_test_frame(TEST_SEPARATOR, 1000000, (i + 1) * 1000000, 50, &frame, &step));
        assert(frame.separator_pct == (i % 2 ? 0 : 50));
    }
    for (unsigned i = 0; i < 16; ++i) {
        assert(hardware_test_frame(TEST_BRIGHTNESS, 1000000, (i + 1) * 1000000, 50, &frame, &step));
        assert(frame.brightness == i);
    }
    assert(hardware_test_frame(TEST_BUZZER, 1000000, 1499999, 50, &frame, &step));
    assert(frame.buzzer_on && frame.buzzer_until_us == 1500000);
    assert(!hardware_test_frame(TEST_BUZZER, 1000000, 1500000, 50, &frame, &step));
    const unsigned periods[] = {1000000, 4000000, 3000000, 2000000};
    for (unsigned i = 0; i < 4; ++i) {
        unsigned id = TEST_RHYTHM_CLASSIC + i;
        assert(hardware_test_duration(id) == periods[i]);
        assert(hardware_test_frame(id, 1000000, 1000000, 50, &frame, &step));
        assert(frame.buzzer_on && frame.buzzer_until_us > 1000000);
        assert(hardware_test_frame(id, 1000000, 1000000 + periods[i] - 1, 50, &frame, &step));
        assert(!frame.buzzer_on && !frame.buzzer_until_us);
        assert(!hardware_test_frame(id, 1000000, 1000000 + periods[i], 50, &frame, &step));
    }
}

static void check_session(void)
{
    // Testele canalului nu trebuie să concureze cu sarcina reală de control din QEMU.
    vTaskSuspendAll();
    assert(!test_session_request(TEST_RHYTHM_MARCH + 1, 1000000));
    uint32_t ticket = test_session_request(TEST_ALL, 1000000);
    assert(ticket && !test_session_request(TEST_BUZZER, 1000000));
    assert(test_session_poll(1000000, true, false));
    assert(!test_session_command(ticket + 1, 2000000, false));
    assert(test_session_command(ticket, 3000000, false));
    assert(!test_session_poll(8000000, true, false));
    assert(test_session_snapshot().state == TEST_STOPPED);
    ticket = test_session_request(TEST_BUZZER, 10000000);
    assert(test_session_poll(10000000, true, false));
    sensor_sample_t sensor = {0}; light_sample_t light = {0}; output_frame_t frame = {0};
    assert(test_session_step(10000000, 0, ESP_OK, 50, &sensor, &light, &frame));
    assert(frame.buzzer_on && frame.buzzer_until_us == 10500000);
    assert(!test_session_step(10500000, 0, ESP_OK, 50, &sensor, &light, &frame));
    assert(test_session_snapshot().state == TEST_DONE);
    ticket = test_session_request(TEST_BUTTONS, 20000000);
    assert(test_session_poll(20000000, true, false));
    assert(test_session_step(20010000, 3, ESP_OK, 50, &sensor, &light, &frame));
    assert(test_session_snapshot().keys == 3 && test_session_snapshot().pressed == 3);
    assert(test_session_step(20015000, 0, ESP_OK, 50, &sensor, &light, &frame));
    assert(test_session_snapshot().keys == 0 && test_session_snapshot().released == 3);
    assert(!test_session_poll(20020000, false, false));
    assert(test_session_snapshot().state == TEST_STOPPED);
    ticket = test_session_request(TEST_TEMPERATURE, 30000000);
    assert(test_session_poll(30000000, true, false));
    assert(test_session_step(30000000, 0, ESP_OK, 50, &sensor, &light, &frame));
    sensor = (sensor_sample_t){.timestamp_us = 30001000, .error = ESP_ERR_INVALID_CRC};
    assert(!test_session_step(30001000, 0, ESP_OK, 50, &sensor, &light, &frame));
    assert(test_session_snapshot().state == TEST_FAILED && !test_session_snapshot().value_valid);
    assert(test_session_request(TEST_I2C, 40000000));
    assert(test_session_poll(40000000, true, false));
    ticket = test_session_scan_ticket();
    bus_scan_t scan = {.ticket = ticket, .complete = true};
    scan.addresses[0x70 / 8] = 1;
    test_session_publish_scan(scan);
    assert(!test_session_step(40001000, 0, ESP_OK, 50, &sensor, &light, &frame));
    assert(test_session_snapshot().state == TEST_DONE && test_session_snapshot().scan.addresses[14] == 1);
    xTaskResumeAll();
}

void check_hardware_tests(void)
{
    check_patterns();
    check_session();
    puts("SIM T6.07 HARDWARE OK");
}
