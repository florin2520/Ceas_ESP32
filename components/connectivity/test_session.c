#include "test_session.h"
#include "freertos/FreeRTOS.h"

enum { LEASE_US = 5000000 };
static portMUX_TYPE test_lock = portMUX_INITIALIZER_UNLOCKED;
static test_result_t result;
static int64_t lease_until;
static bool stop_requested;

static bool busy(void)
{
    return result.state == TEST_QUEUED || result.state == TEST_RUNNING;
}

bool test_session_busy(void)
{
    portENTER_CRITICAL(&test_lock);
    bool active = busy();
    portEXIT_CRITICAL(&test_lock);
    return active;
}

uint32_t test_session_request(unsigned id, int64_t now)
{
    if (!hardware_test_duration(id)) return 0;
    portENTER_CRITICAL(&test_lock);
    uint32_t ticket = 0;
    if (!busy()) {
        ticket = result.ticket + 1;
        if (!ticket) ticket = 1;
        result = (test_result_t){.ticket = ticket, .id = id, .state = TEST_QUEUED};
        lease_until = now + LEASE_US;
        stop_requested = false;
    }
    portEXIT_CRITICAL(&test_lock);
    return ticket;
}

bool test_session_command(uint32_t ticket, int64_t now, bool stop)
{
    portENTER_CRITICAL(&test_lock);
    bool accepted = ticket && ticket == result.ticket && busy() && now < lease_until && !stop_requested;
    if (accepted) {
        if (stop) stop_requested = true;
        else lease_until = now + LEASE_US;
    }
    portEXIT_CRITICAL(&test_lock);
    return accepted;
}

test_result_t test_session_snapshot(void)
{
    portENTER_CRITICAL(&test_lock);
    test_result_t copy = result;
    portEXIT_CRITICAL(&test_lock);
    return copy;
}

bool test_session_poll(int64_t now, bool allowed, bool cancel)
{
    portENTER_CRITICAL(&test_lock);
    if (busy() && (stop_requested || now >= lease_until || cancel)) result.state = TEST_STOPPED;
    if (busy() && !allowed) {
        result.error = ESP_ERR_INVALID_STATE;
        result.state = result.state == TEST_QUEUED ? TEST_FAILED : TEST_STOPPED;
    }
    if (result.state == TEST_QUEUED) {
        result.state = TEST_RUNNING;
        result.started_us = now;
    }
    bool active = result.state == TEST_RUNNING;
    portEXIT_CRITICAL(&test_lock);
    return active;
}

uint32_t test_session_scan_ticket(void)
{
    portENTER_CRITICAL(&test_lock);
    uint32_t ticket = result.state == TEST_RUNNING && result.id == TEST_I2C ? result.ticket : 0;
    portEXIT_CRITICAL(&test_lock);
    return ticket;
}

void test_session_publish_scan(bus_scan_t scan)
{
    portENTER_CRITICAL(&test_lock);
    if (result.state == TEST_RUNNING && scan.ticket == result.ticket) result.scan = scan;
    portEXIT_CRITICAL(&test_lock);
}

bool test_session_step(int64_t now, unsigned keys, esp_err_t buttons_error, uint8_t separator_max,
                       const sensor_sample_t *temperature, const light_sample_t *light,
                       output_frame_t *frame)
{
    display_status_t display = status_read_display();
    portENTER_CRITICAL(&test_lock);
    if (result.state != TEST_RUNNING) {
        portEXIT_CRITICAL(&test_lock);
        return false;
    }
    if (stop_requested || now >= lease_until) result.state = TEST_STOPPED;
    if (result.state == TEST_RUNNING) {
        const unsigned id = result.id;
        if (id == TEST_BUTTONS) {
            result.pressed |= keys & ~result.keys;
            result.released |= result.keys & ~keys;
        }
        result.keys = keys;
        if (id == TEST_BUTTONS && buttons_error != ESP_OK) result.error = buttons_error;
        if (id == TEST_TEMPERATURE && temperature->timestamp_us >= result.started_us) {
            result.value_valid = temperature->valid;
            result.value = temperature->raw_sixteenths;
            result.error = temperature->valid ? ESP_OK : temperature->error != ESP_OK ? temperature->error : ESP_ERR_INVALID_RESPONSE;
            result.state = TEST_DONE;
        }
        if (id == TEST_LIGHT) {
            result.value_valid = light->timestamp_us >= result.started_us && now >= light->timestamp_us &&
                                 now - light->timestamp_us <= 1000000 && light->error == ESP_OK;
            if (light->timestamp_us >= result.started_us) {
                result.value = light->raw;
                result.error = light->error;
            }
        }
        if (id == TEST_I2C && result.scan.complete) {
            result.error = result.scan.error;
            result.state = TEST_DONE;
        }
        if ((id <= TEST_NUMBERS || id == TEST_BRIGHTNESS) && display.timestamp_us >= result.started_us && !display.ready)
            result.error = display.error == ESP_OK ? ESP_ERR_NOT_FOUND : display.error;
        if (result.error != ESP_OK) result.state = TEST_FAILED;
        if (result.state == TEST_RUNNING && !hardware_test_frame(id, result.started_us, now, separator_max, frame, &result.step)) {
            if (id == TEST_TEMPERATURE || id == TEST_I2C || (id == TEST_LIGHT && !result.value_valid)) {
                result.error = ESP_ERR_TIMEOUT;
                result.state = TEST_FAILED;
            } else result.state = TEST_DONE;
        }
    }
    bool active = result.state == TEST_RUNNING;
    portEXIT_CRITICAL(&test_lock);
    return active;
}
