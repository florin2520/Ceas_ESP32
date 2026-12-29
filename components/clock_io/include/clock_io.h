#pragma once

#include "clock_types.h"
#include "esp_err.h"

enum { HT16K33_RAM_BYTES = 16 };

typedef struct {
    output_frame_t current;
    uint8_t display_ram[HT16K33_RAM_BYTES];
} clock_io_t;

typedef struct {
    int64_t timestamp_us;
    esp_err_t error;
    uint8_t responders, brightness;
    bool ready;
} display_status_t;

typedef struct {
    uint32_t ticket;
    bool complete;
    esp_err_t error;
    uint8_t addresses[16];
} bus_scan_t;

// Imagine completă a RAM U7, fără adresa registrului sau comenzi I²C.
void display_encode(const uint8_t segments[4], uint8_t ram[HT16K33_RAM_BYTES]);

void clock_io_init(clock_io_t *io);
void clock_io_separator(uint8_t pct);

// Actualizează numai starea logică. Un cadru invalid nu modifică starea anterioară.
bool clock_io_apply(clock_io_t *io, const output_frame_t *frame, int64_t now_us);
void clock_io_expire_buzzer(clock_io_t *io, int64_t now_us);
void clock_io_buzzer(int64_t until_us);

// Exclusiv din io_task. Timp monoton în microsecunde, inclusiv în lipsa cadrelor noi.
void clock_io_poll_display(int64_t now_us, const clock_io_t *io);
// Citire numai din io_task, după verificarea magistralei.
display_status_t clock_io_display_status(void);
// O singură adresă per apel; în cazul unei erori rezultatul poate fi parțial.
bus_scan_t clock_io_scan_step(uint32_t ticket);
