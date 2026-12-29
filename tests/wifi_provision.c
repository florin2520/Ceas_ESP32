// Imagine separată pentru inițializare, fără sarcinile normale ale ceasului.
#include <stdio.h>
#include <string.h>
#include "esp_efuse.h"
#include "esp_partition.h"
#include "esp_random.h"
#include "esp_rom_serial_output.h"
#include "esp_timer.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "nvs_sec_provider.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "clock_tasks.h"

// Pentru această placă rezervăm KEY5, după verificarea rolurilor eFuse.
enum { PROVISION_KEY = 5 };

static void clear_buffer(void *ptr, size_t size)
{
    volatile uint8_t *p = ptr;
    while (size--) *p++ = 0;
}

static const esp_partition_t *credential_partition(void)
{
    const esp_partition_t *part = esp_partition_find_first(ESP_PARTITION_TYPE_DATA,
                                                           ESP_PARTITION_SUBTYPE_DATA_NVS,
                                                           "wifi_nvs");
    if (!part || part->address != 0x1c000 || part->size != 0x4000 || part->encrypted)
        return NULL;
    return part;
}

static bool partition_blank(const esp_partition_t *part)
{
    uint8_t bytes[128];
    for (size_t offset = 0; offset < part->size; offset += sizeof(bytes)) {
        if (esp_partition_read(part, offset, bytes, sizeof(bytes)) != ESP_OK) return false;
        for (size_t i = 0; i < sizeof(bytes); ++i) {
            if (bytes[i] != 0xff) return false;
        }
    }
    return true;
}

static bool permitted(unsigned key, bool *create)
{
    if (key != PROVISION_KEY) return false;
    unsigned count = 0;
    for (unsigned i = 0; i < 6; ++i) {
        if (esp_efuse_get_key_purpose(EFUSE_BLK_KEY0 + i) == ESP_EFUSE_KEY_PURPOSE_HMAC_UP)
            ++count;
    }
    const esp_efuse_block_t block = EFUSE_BLK_KEY0 + key;
    *create = count == 0;
    if (*create) return esp_efuse_key_block_unused(block);
    return count == 1 && esp_efuse_get_key_purpose(block) == ESP_EFUSE_KEY_PURPOSE_HMAC_UP &&
           esp_efuse_get_key_dis_read(block) && esp_efuse_get_key_dis_write(block);
}

static esp_err_t provision(unsigned key, const char *pass)
{
    const esp_partition_t *part = credential_partition();
    bool create;
    if (!part || !permitted(key, &create)) return ESP_ERR_INVALID_STATE;
    if (create && !partition_blank(part)) return ESP_ERR_INVALID_STATE;
    nvs_sec_config_hmac_t config = {.hmac_key_id = key};
    nvs_sec_scheme_t *scheme = NULL;
    esp_err_t err = nvs_sec_provider_register_hmac(&config, &scheme);
    if (err != ESP_OK) return err;
    nvs_sec_cfg_t keys = {0};
    // Singurul apel care poate programa eFuse există în această imagine.
    // Comanda explicită, cheia selectată și partiția goală au fost verificate.
    err = create ? nvs_flash_generate_keys_v2(scheme, &keys) :
                   nvs_flash_read_security_cfg_v2(scheme, &keys);
    const esp_efuse_block_t block = EFUSE_BLK_KEY0 + key;
    if (err == ESP_OK && (!esp_efuse_get_key_dis_read(block) ||
        !esp_efuse_get_key_dis_write(block) ||
        esp_efuse_get_key_purpose(block) != ESP_EFUSE_KEY_PURPOSE_HMAC_UP))
        err = ESP_ERR_INVALID_STATE;
    if (err == ESP_OK) err = nvs_flash_secure_init_partition(part->label, &keys);
    clear_buffer(&keys, sizeof(keys));
    if (err != ESP_OK) return err;
    nvs_handle_t handle;
    err = nvs_open_from_partition(part->label, "wifi", NVS_READWRITE, &handle);
    if (err != ESP_OK) return err;
    size_t size = 0;
    err = nvs_get_str(handle, "ap_pass", NULL, &size);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        err = nvs_set_str(handle, "ap_pass", pass);
        if (err == ESP_OK) err = nvs_commit(handle);
        if (err == ESP_OK) {
            char check[64] = {0};
            size = sizeof(check);
            err = nvs_get_str(handle, "ap_pass", check, &size);
            if (err == ESP_OK && strcmp(check, pass)) err = ESP_ERR_INVALID_RESPONSE;
            clear_buffer(check, sizeof(check));
        }
    } else if (err == ESP_OK) {
        // Nu înlocuim o parolă deja salvată.
        err = ESP_ERR_INVALID_STATE;
    }
    nvs_close(handle);
    return err;
}

esp_err_t __wrap_clock_tasks_start(void)
{
    if (!credential_partition()) {
        puts("CEAS_INIT ERROR TABLE");
        return ESP_ERR_INVALID_STATE;
    }
    const uint32_t nonce = esp_random();
    const int64_t end = esp_timer_get_time() + 180000000;
    int64_t next = 0;
    char line[96] = {0};
    unsigned length = 0;
    bool overflow = false;
    while (esp_timer_get_time() < end) {
        int64_t now = esp_timer_get_time();
        if (now >= next && length == 0 && !overflow) {
            unsigned mask = 0;
            for (unsigned i = 0; i < 6; ++i) {
                bool create;
                if (permitted(i, &create)) mask |= 1U << i;
            }
            printf("CEAS_INIT READY %08lx %02x\n", (unsigned long)nonce, mask);
            fflush(stdout);
            next = now + 2000000;
        }
        uint8_t c;
        if (esp_rom_output_rx_one_char(&c) != 0) {
            vTaskDelay(pdMS_TO_TICKS(10));
            continue;
        }
        if (c != '\n') {
            if (length + 1 < sizeof(line) && c >= 32 && c <= 126) line[length++] = c;
            else overflow = true;
            continue;
        }
        // Format fix: "CEASINIT1 <nonce-hex> <key> <parola>\n".
        char prefix[24];
        int n = snprintf(prefix, sizeof(prefix), "CEASINIT1 %08lx ", (unsigned long)nonce);
        bool valid = !overflow && length >= (unsigned)n + 2 + 16 &&
                     length <= (unsigned)n + 2 + 63 &&
                     !memcmp(line, prefix, n) && line[n] >= '0' && line[n] <= '5' &&
                     line[n + 1] == ' ';
        if (!valid) {
            clear_buffer(line, sizeof(line));
            length = 0;
            overflow = false;
            puts("CEAS_INIT INVALID");
            continue;
        }
        esp_err_t err = provision(line[n] - '0', line + n + 2);
        clear_buffer(line, sizeof(line));
        if (err == ESP_OK) puts("CEAS_INIT OK");
        else printf("CEAS_INIT ERROR %s\n", esp_err_to_name(err));
        fflush(stdout);
        return ESP_OK;
    }
    clear_buffer(line, sizeof(line));
    puts("CEAS_INIT EXPIRED");
    return ESP_OK;
}
