#pragma once
#include "hardware_test.h"
#include "public_status.h"

typedef enum { TEST_IDLE, TEST_QUEUED, TEST_RUNNING, TEST_DONE, TEST_STOPPED, TEST_FAILED } test_state_t;
typedef struct {
    uint32_t ticket;
    unsigned id, step, keys, pressed, released;
    test_state_t state;
    int64_t started_us;
    bool value_valid;
    int value;
    esp_err_t error;
    bus_scan_t scan;
} test_result_t;

bool test_session_busy(void);
uint32_t test_session_request(unsigned id, int64_t now);
bool test_session_command(uint32_t ticket, int64_t now, bool stop);
test_result_t test_session_snapshot(void);
bool test_session_poll(int64_t now, bool allowed, bool cancel);
bool test_session_step(int64_t now, unsigned keys, esp_err_t buttons_error, uint8_t separator_max,
                       const sensor_sample_t *temperature, const light_sample_t *light,
                       output_frame_t *frame);
uint32_t test_session_scan_ticket(void);
void test_session_publish_scan(bus_scan_t scan);
