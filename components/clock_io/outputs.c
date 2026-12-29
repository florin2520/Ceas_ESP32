#include "clock_io.h"
#include "board.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"

#include <string.h>

void display_encode(const uint8_t segments[4], uint8_t ram[HT16K33_RAM_BYTES])
{
    // U1–U4 sunt pe COM3–COM0. ROW3–ROW10 corespund segmentelor a–g și dp.
    memset(ram, 0, HT16K33_RAM_BYTES);
    for (unsigned digit = 0; digit < 4; ++digit) {
        const unsigned offset = 2 * (3 - digit);
        const uint16_t rows = (uint16_t)segments[digit] << 3;
        ram[offset] = (uint8_t)rows;
        ram[offset + 1] = (uint8_t)(rows >> 8);
    }
}

void clock_io_init(clock_io_t *io)
{
    *io = (clock_io_t){0};
}

bool clock_io_apply(clock_io_t *io, const output_frame_t *frame, int64_t now_us)
{
    if (frame->brightness > 15 || frame->separator_pct > 100) {
        return false;
    }

    io->current = *frame;
    display_encode(frame->segments, io->display_ram);
    // Un cadru întârziat nu trebuie să repornească buzzerul.
    clock_io_expire_buzzer(io, now_us);
    return true;
}

void clock_io_expire_buzzer(clock_io_t *io, int64_t now_us)
{
    if (!io->current.buzzer_on || io->current.buzzer_until_us <= now_us) {
        io->current.buzzer_on = false;
        io->current.buzzer_until_us = 0;
    }
}

static portMUX_TYPE buzzer_lock = portMUX_INITIALIZER_UNLOCKED;
static esp_timer_handle_t buzzer_timer;
static int64_t buzzer_deadline;

static void buzzer_timeout(void *arg)
{
    // Oprire de siguranță, inclusiv în timpul unei tranzacții I2C.
    portENTER_CRITICAL(&buzzer_lock);
    if (buzzer_deadline && esp_timer_get_time() >= buzzer_deadline) {
        board_buzzer_set(false);
        buzzer_deadline = 0;
    }
    portEXIT_CRITICAL(&buzzer_lock);
}

void clock_io_buzzer(int64_t until_us)
{
    int64_t now = esp_timer_get_time();
    if (until_us <= now) until_us = 0;
    portENTER_CRITICAL(&buzzer_lock);
    bool unchanged = buzzer_deadline == until_us;
    portEXIT_CRITICAL(&buzzer_lock);
    if (unchanged) return;
    if (buzzer_timer) esp_timer_stop(buzzer_timer);
    if (until_us && !buzzer_timer) {
        const esp_timer_create_args_t config = {.callback = buzzer_timeout, .name = "buzz_off"};
        esp_err_t err = esp_timer_create(&config, &buzzer_timer);
        if (err != ESP_OK) {
            ESP_LOGW("buzzer", "Temporizator indisponibil (%s)", esp_err_to_name(err));
            until_us = 0;
        }
    }
    portENTER_CRITICAL(&buzzer_lock);
    buzzer_deadline = until_us;
    board_buzzer_set(false);
    portEXIT_CRITICAL(&buzzer_lock);
    if (!until_us) return;
    now = esp_timer_get_time();
    if (until_us <= now || esp_timer_start_once(buzzer_timer, until_us - now) != ESP_OK) {
        portENTER_CRITICAL(&buzzer_lock);
        buzzer_deadline = 0;
        portEXIT_CRITICAL(&buzzer_lock);
        return;
    }
    portENTER_CRITICAL(&buzzer_lock);
    if (buzzer_deadline == until_us && esp_timer_get_time() < until_us)
        board_buzzer_set(true);
    portEXIT_CRITICAL(&buzzer_lock);
}
