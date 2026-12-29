#include "clock_io.h"
#include <string.h>

#include "board_i2c.h"
#include "driver/i2c_master.h"
#include "esp_log.h"

static const char *const TAG = "ht16k33";
static display_status_t display_status;
static i2c_master_bus_handle_t bus;

display_status_t clock_io_display_status(void)
{
    return display_status;
}
enum {
    ADDRESS_BASE = 0x70,
    ADDRESS_COUNT = 8,
    PROBE_TIMEOUT_MS = 40,
    SCAN_INTERVAL_US = 1000000,
    ERROR_LIMIT = 3,
    RECOVERY_INTERVAL_US = 5000000,
    STARTUP_REPORT_US = 5000000,
};

bus_scan_t clock_io_scan_step(uint32_t ticket)
{
    static bus_scan_t scan;
    static unsigned address;
    if (scan.ticket != ticket) {
        scan = (bus_scan_t){.ticket = ticket};
        address = 0x08;
    }
    if (!ticket || scan.complete) return scan;
    esp_err_t err = bus ? i2c_master_probe(bus, address, PROBE_TIMEOUT_MS) : ESP_ERR_INVALID_STATE;
    if (err == ESP_OK) scan.addresses[address / 8] |= 1U << (address % 8);
    else if (err != ESP_ERR_NOT_FOUND) {
        scan.error = err;
        scan.complete = true;
    }
    if (++address > 0x77) scan.complete = true;
    return scan;
}

// U7 are trei biți de adresă. Nu trimitem comenzi până la identificarea pe placă.
static esp_err_t scan_addresses(i2c_master_bus_handle_t bus, uint8_t *responders)
{
    uint8_t mask = 0;
    for (unsigned bit = 0; bit < ADDRESS_COUNT; ++bit) {
        const esp_err_t err = i2c_master_probe(bus, ADDRESS_BASE + bit, PROBE_TIMEOUT_MS);
        if (err == ESP_OK) {
            mask |= 1U << bit;
        } else if (err != ESP_ERR_NOT_FOUND) {
            // O scanare întreruptă nu poate confirma un răspuns unic.
            return err;
        }
    }

    *responders = mask;
    return ESP_OK;
}

static void report_scan(esp_err_t err, uint8_t responders)
{
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "Eroare magistrală I2C (%s)", esp_err_to_name(err));
        return;
    }
    if (responders == 0) {
        ESP_LOGW(TAG, "Niciun răspuns I2C la 0x70-0x77");
        return;
    }
    if ((responders & (responders - 1)) != 0) {
        ESP_LOGW(TAG, "Mai multe adrese active, U7 neidentificat");
    }
    for (unsigned bit = 0; bit < ADDRESS_COUNT; ++bit) {
        if (responders & (1U << bit)) {
            ESP_LOGI(TAG, "ACK I2C la 0x%02X (7 biți)", ADDRESS_BASE + bit);
        }
    }
}

static esp_err_t send_display(i2c_master_bus_handle_t bus, const clock_io_t *io, bool init)
{
    static i2c_master_dev_handle_t dev;
    static uint8_t sent[HT16K33_RAM_BYTES];
    static uint8_t brightness;
    esp_err_t err;
    if (!dev) {
        const i2c_device_config_t cfg = {
            .dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = ADDRESS_BASE,
            .scl_speed_hz = 100000,
        };
        err = i2c_master_bus_add_device(bus, &cfg, &dev);
        if (err != ESP_OK) return err;
    }
    if (init) {
        const uint8_t commands[] = {0x21, 0x80};
        for (unsigned i = 0; i < sizeof(commands); ++i) {
            err = i2c_master_transmit(dev, &commands[i], 1, PROBE_TIMEOUT_MS);
            if (err != ESP_OK) return err;
        }
    }
    if (init || brightness != io->current.brightness) {
        const uint8_t cmd = 0xe0 | io->current.brightness;
        err = i2c_master_transmit(dev, &cmd, 1, PROBE_TIMEOUT_MS);
        if (err != ESP_OK) return err;
        brightness = io->current.brightness;
    }
    if (init || memcmp(sent, io->display_ram, sizeof(sent))) {
        uint8_t packet[1 + HT16K33_RAM_BYTES] = {0};
        memcpy(packet + 1, io->display_ram, sizeof(sent));
        err = i2c_master_transmit(dev, packet, sizeof(packet), PROBE_TIMEOUT_MS);
        if (err != ESP_OK) return err;
        memcpy(sent, io->display_ram, sizeof(sent));
    }
    if (!init) return ESP_OK;
    const uint8_t enable = 0x81;
    return i2c_master_transmit(dev, &enable, 1, PROBE_TIMEOUT_MS);
}

void clock_io_poll_display(int64_t now_us, const clock_io_t *io)
{
    // O singură magistrală, deținută exclusiv de io_task pe durata aplicației.
    static int64_t next_scan_us;
    static unsigned consecutive_errors;
    static bool startup_reported;
    static esp_err_t last_error;
    static uint8_t last_responders;

    static bool ready;
    const bool scan = now_us >= next_scan_us;
    if (!scan && !ready) return;
    const bool first_scan = next_scan_us == 0;

    esp_err_t err = ESP_OK;
    if (bus == NULL) {
        err = board_display_bus_open(&bus);
    } else if (consecutive_errors != 0) {
        // Resetăm numai magistrala, fără să dezactivăm OE.
        err = i2c_master_bus_reset(bus);
    }

    uint8_t responders = scan ? 0 : last_responders;
    if (scan && err == ESP_OK) {
        err = scan_addresses(bus, &responders);
    }
    if (err == ESP_OK && responders == 1) {
        err = send_display(bus, io, !ready);
    }
    ready = err == ESP_OK && responders == 1;
    // Păstrăm rezultatul scanării periodice și eventualele erori de scriere.
    if (scan || !ready || display_status.brightness != io->current.brightness) {
        display_status = (display_status_t){
            .timestamp_us = now_us, .error = err, .responders = responders,
            .brightness = io->current.brightness, .ready = ready,
        };
    }
    if (!scan && ready) return;
    // Un NACK este un rezultat valid. Numai erorile magistralei cer recuperare.
    if (err == ESP_OK) {
        consecutive_errors = 0;
    } else if (consecutive_errors < ERROR_LIMIT) {
        ++consecutive_errors;
    }
    next_scan_us = now_us + (consecutive_errors == ERROR_LIMIT ? RECOVERY_INTERVAL_US : SCAN_INTERVAL_US);

    // CH343 se poate reconecta după primul mesaj la alimentarea prin USB.
    const bool startup_report = !startup_reported && now_us >= STARTUP_REPORT_US;
    if (first_scan || startup_report || last_error != err || last_responders != responders) {
        report_scan(err, responders);
        startup_reported = now_us >= STARTUP_REPORT_US;
        last_error = err;
        last_responders = responders;
    }
}
