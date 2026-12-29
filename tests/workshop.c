// Imagine separată T1.06. Nu se leagă în aplicația normală.
#include "board_i2c.h"
#include "board_pins.h"
#include "clock_io.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *const TAG = "atelier";
enum { U7_ADDRESS = 0x70, TIMEOUT_MS = 40 };

static esp_err_t command(i2c_master_dev_handle_t dev, uint8_t value)
{
    return i2c_master_transmit(dev, &value, 1, TIMEOUT_MS);
}

static esp_err_t show(i2c_master_dev_handle_t dev, const uint8_t segments[4])
{
    // Primul octet selectează adresa 0 din RAM.
    uint8_t packet[1 + HT16K33_RAM_BYTES] = {0};
    display_encode(segments, packet + 1);
    return i2c_master_transmit(dev, packet, sizeof(packet), TIMEOUT_MS);
}

static esp_err_t sequence(i2c_master_dev_handle_t dev)
{
    esp_err_t err = command(dev, 0x21);  // Oscilator pornit.
    if (err == ESP_OK) err = command(dev, 0x80);  // Afișaj stins.
    if (err == ESP_OK) err = command(dev, 0xe0);  // Luminozitate minimă.
    if (err == ESP_OK) err = show(dev, (uint8_t[4]){0});
    if (err == ESP_OK) err = command(dev, 0x81);
    if (err != ESP_OK) return err;

    static const char *const names[] = {"a", "b", "c", "d", "e", "f", "g", "dp"};
    for (unsigned digit = 0; digit < 4; ++digit) {
        uint8_t segments[4] = {0};
        for (unsigned bit = 0; bit < 8; ++bit) {
            segments[digit] = 1U << bit;
            err = show(dev, segments);
            if (err != ESP_OK) return err;
            ESP_LOGI(TAG, "U%u COM%u segment %s", digit + 1, 3 - digit, names[bit]);
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
    }

    // Variante de evaluat vizual. Pe șapte segmente M este aproximat prin n.
    err = show(dev, (uint8_t[]){0x54, 0x6e, 0x1e, 0});
    if (err != ESP_OK) return err;
    ESP_LOGI(TAG, "U1 M (n), U2 Y, U3 J, U4 stins");
    vTaskDelay(pdMS_TO_TICKS(5000));
    return ESP_OK;
}

// Înlocuiește doar în imaginea de atelier pornirea sarcinilor normale.
esp_err_t workshop_run(void)
{
    ESP_LOGI(TAG, "ATELIER T1.06 - probă unică după 5 s");
    vTaskDelay(pdMS_TO_TICKS(5000));
    i2c_master_bus_handle_t bus = NULL;
    i2c_master_dev_handle_t dev = NULL;
    esp_err_t err = board_display_bus_open(&bus);
    if (err != ESP_OK) goto finish;

    unsigned mask = 0;
    for (unsigned i = 0; i < 8; ++i) {
        err = i2c_master_probe(bus, U7_ADDRESS + i, TIMEOUT_MS);
        if (err == ESP_OK) {
            ESP_LOGI(TAG, "ACK I2C la 0x%02X", U7_ADDRESS + i);
            mask |= 1U << i;
        } else if (err != ESP_ERR_NOT_FOUND) {
            goto finish;
        }
    }
    if (mask != 1) {
        ESP_LOGW(TAG, "Se cere un singur ACK la 0x70. Fără comenzi.");
        err = mask ? ESP_ERR_INVALID_STATE : ESP_ERR_NOT_FOUND;
        goto finish;
    }

    const i2c_device_config_t config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = U7_ADDRESS,
        .scl_speed_hz = 100000,
    };
    err = i2c_master_bus_add_device(bus, &config, &dev);
    if (err == ESP_OK) {
        err = sequence(dev);
        const esp_err_t off = command(dev, 0x80);
        if (err == ESP_OK) err = off;
    }

finish:
    if (err != ESP_OK) {
        // Dacă U7 nu mai răspunde, blocăm selecția cifrelor prin U10 și U8/U9.
        ESP_ERROR_CHECK_WITHOUT_ABORT(gpio_set_level(BOARD_DISPLAY_OE_GPIO, 0));
        ESP_LOGE(TAG, "Probă oprită (%s)", esp_err_to_name(err));
    } else {
        ESP_LOGI(TAG, "ATELIER finalizat, afișaj stins");
    }
    if (dev) ESP_ERROR_CHECK_WITHOUT_ABORT(i2c_master_bus_rm_device(dev));
    if (bus) ESP_ERROR_CHECK_WITHOUT_ABORT(i2c_del_master_bus(bus));
    return err;
}

#ifndef WORKSHOP_TEST
esp_err_t __wrap_clock_tasks_start(void)
{
    return workshop_run();
}
#endif
