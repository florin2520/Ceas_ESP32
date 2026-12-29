#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "ota_transfer.h"
#include "esp_app_desc.h"
#include "esp_image_format.h"
#include "esp_ota_ops.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "psa/crypto.h"

static bool mock;
static const esp_partition_t active = {.type = ESP_PARTITION_TYPE_APP, .subtype = ESP_PARTITION_SUBTYPE_APP_OTA_0,
    .address = 0x20000, .size = OTA_MAX_IMAGE_BYTES};
static const esp_partition_t inactive = {.type = ESP_PARTITION_TYPE_APP, .subtype = ESP_PARTITION_SUBTYPE_APP_OTA_1,
    .address = 0x210000, .size = OTA_MAX_IMAGE_BYTES};
static uint8_t payload[8192], received[8192];
static unsigned begins, writes, ends, aborts, selections;
static size_t received_size;
static bool invalid_signature, wrong_length;

const esp_partition_t *__real_esp_ota_get_running_partition(void);
const esp_partition_t *__wrap_esp_ota_get_running_partition(void)
{
    return mock ? &active : __real_esp_ota_get_running_partition();
}
const esp_partition_t *__real_esp_ota_get_boot_partition(void);
const esp_partition_t *__wrap_esp_ota_get_boot_partition(void)
{
    return mock ? &active : __real_esp_ota_get_boot_partition();
}
const esp_partition_t *__real_esp_ota_get_next_update_partition(const esp_partition_t *start);
const esp_partition_t *__wrap_esp_ota_get_next_update_partition(const esp_partition_t *start)
{
    return mock ? &inactive : __real_esp_ota_get_next_update_partition(start);
}
esp_err_t __real_esp_ota_begin(const esp_partition_t *, size_t, esp_ota_handle_t *);
esp_err_t __wrap_esp_ota_begin(const esp_partition_t *p, size_t size, esp_ota_handle_t *handle)
{
    if (!mock) return __real_esp_ota_begin(p, size, handle);
    assert(p == &inactive && size == OTA_WITH_SEQUENTIAL_WRITES);
    ++begins; received_size = 0; *handle = 42;
    return ESP_OK;
}
esp_err_t __real_esp_ota_write(esp_ota_handle_t, const void *, size_t);
esp_err_t __wrap_esp_ota_write(esp_ota_handle_t handle, const void *data, size_t length)
{
    if (!mock) return __real_esp_ota_write(handle, data, length);
    assert(handle == 42 && length <= OTA_CHUNK_BYTES && received_size + length <= sizeof(received));
    memcpy(received + received_size, data, length);
    received_size += length; ++writes;
    return ESP_OK;
}
esp_err_t __real_esp_ota_end(esp_ota_handle_t);
esp_err_t __wrap_esp_ota_end(esp_ota_handle_t handle)
{
    if (!mock) return __real_esp_ota_end(handle);
    assert(handle == 42 && received_size == sizeof(payload));
    ++ends;
    return invalid_signature ? ESP_ERR_OTA_VALIDATE_FAILED : ESP_OK;
}
esp_err_t __real_esp_ota_abort(esp_ota_handle_t);
esp_err_t __wrap_esp_ota_abort(esp_ota_handle_t handle)
{
    if (!mock) return __real_esp_ota_abort(handle);
    assert(handle == 42); ++aborts;
    return ESP_OK;
}
esp_err_t __real_esp_image_verify(esp_image_load_mode_t, const esp_partition_pos_t *, esp_image_metadata_t *);
esp_err_t __wrap_esp_image_verify(esp_image_load_mode_t mode, const esp_partition_pos_t *p, esp_image_metadata_t *m)
{
    if (!mock) return __real_esp_image_verify(mode, p, m);
    assert(mode == ESP_IMAGE_VERIFY);
    assert(p->offset == inactive.address && p->size == sizeof(payload));
    m->image_len = wrong_length ? sizeof(payload) - 4096 : sizeof(payload);
    return ESP_OK;
}
esp_err_t __real_esp_ota_set_boot_partition(const esp_partition_t *);
esp_err_t __wrap_esp_ota_set_boot_partition(const esp_partition_t *p)
{
    if (!mock) return __real_esp_ota_set_boot_partition(p);
    assert(p == &inactive); ++selections;
    return ESP_OK;
}

static void authorize(uint8_t ticket[OTA_TICKET_BYTES], const uint8_t digest[OTA_DIGEST_BYTES])
{
    int64_t now = esp_timer_get_time();
    ++ticket[0];
    assert(ota_session_request(ticket, sizeof(payload), digest, now));
    assert(ota_session_poll(now, true));
    output_frame_t frame = {0};
    assert(ota_session_frame(now, &frame));
    ota_session_displayed(&frame, true);
    ota_session_buttons(now + 1000, 0, 0);
    ota_session_buttons(now + 2000, 1, 1);
    ota_session_buttons(now + 3002000, 1, 1);
    assert(ota_transfer_begin(ticket, sizeof(payload), digest) == ESP_OK);
}

static void send_payload(void)
{
    for (size_t offset = 0; offset < sizeof(payload); offset += OTA_CHUNK_BYTES)
        assert(ota_transfer_write(payload + offset, OTA_CHUNK_BYTES) == ESP_OK);
}

void check_ota_transfer(void)
{
    // Această probă folosește canalele reale HTTP–storage și simulează numai operațiile Flash.
    TaskHandle_t control = xTaskGetHandle("control_task");
    assert(control);
    vTaskSuspend(control);
    vTaskDelay(pdMS_TO_TICKS(100));  // Permite inițializarea canalului în storage_task.
#if CONFIG_SECURE_SIGNED_APPS_RSA_SCHEME
    // Verificăm imaginea semnată din Flash înainte de a activa simularea scrierilor.
    const esp_partition_t *running = esp_ota_get_running_partition();
    assert(running);
    const esp_partition_pos_t position = {.offset = running->address, .size = running->size};
    esp_image_metadata_t metadata = {0};
    assert(esp_image_verify(ESP_IMAGE_VERIFY, &position, &metadata) == ESP_OK);
    printf("SIM OTA RSA LENGTH %lu\n", (unsigned long)metadata.image_len);
#endif
    mock = true;
    esp_image_header_t header = {.magic = ESP_IMAGE_HEADER_MAGIC, .chip_id = ESP_CHIP_ID_ESP32C3,
        .spi_size = ESP_IMAGE_FLASH_SIZE_4MB, .segment_count = 1, .hash_appended = 1};
    esp_app_desc_t desc = {.magic_word = ESP_APP_DESC_MAGIC_WORD, .project_name = "Ceas_ESP32"};
    memcpy(payload, &header, sizeof(header));
    memcpy(payload + sizeof(header) + sizeof(esp_image_segment_header_t), &desc, sizeof(desc));
    payload[4096] = 0xe7;
    uint8_t digest[OTA_DIGEST_BYTES], ticket[OTA_TICKET_BYTES] = {20};
    size_t hash_len;
    assert(psa_crypto_init() == PSA_SUCCESS);
    assert(psa_hash_compute(PSA_ALG_SHA_256, payload, sizeof(payload), digest, sizeof(digest), &hash_len) == PSA_SUCCESS);
    assert(hash_len == sizeof(digest));
    assert(ota_transfer_begin(ticket, sizeof(payload), digest) == ESP_ERR_INVALID_STATE);
    authorize(ticket, digest);
    payload[0] = 0;
    assert(ota_transfer_write(payload, OTA_CHUNK_BYTES) == ESP_ERR_INVALID_ARG && !begins);
    payload[0] = ESP_IMAGE_HEADER_MAGIC;
    // O imagine pentru alt cip trebuie respinsă înainte de deschiderea slotului OTA.
    header.chip_id = ESP_CHIP_ID_ESP32S3;
    memcpy(payload, &header, sizeof(header));
    authorize(ticket, digest);
    assert(ota_transfer_write(payload, OTA_CHUNK_BYTES) == ESP_ERR_INVALID_ARG);
    assert(!begins && !selections);
    header.chip_id = ESP_CHIP_ID_ESP32C3;
    memcpy(payload, &header, sizeof(header));
    authorize(ticket, digest);
    assert(ota_transfer_write(payload, OTA_CHUNK_BYTES) == ESP_OK);
    ota_transfer_abort(ESP_ERR_TIMEOUT);
    vTaskDelay(pdMS_TO_TICKS(100));
    assert(aborts == 1 && selections == 0 && !ota_session_transferring());
    authorize(ticket, digest);
    payload[7000] ^= 1;
    send_payload();
    assert(ota_transfer_end() == ESP_ERR_INVALID_CRC && !ends && !selections);
    payload[7000] ^= 1;
    authorize(ticket, digest);
    invalid_signature = true; send_payload();
    assert(ota_transfer_end() == ESP_ERR_OTA_VALIDATE_FAILED && ends == 1 && !selections);
    invalid_signature = false;
    authorize(ticket, digest);
    wrong_length = true; send_payload();
    assert(ota_transfer_end() == ESP_ERR_INVALID_SIZE && ends == 2 && !selections);
    wrong_length = false;
    authorize(ticket, digest);
    send_payload();
    assert(ota_transfer_end() == ESP_OK && ends == 3 && selections == 1);
    assert(received_size == sizeof(payload) && !memcmp(received, payload, sizeof(payload)));
    int64_t now = esp_timer_get_time();
    ota_session_reply_sent(now);
    assert(!ota_session_restart_ready(now, true));
    assert(!ota_session_restart_ready(now + 10000000, true));
    assert(!ota_session_restart_ready(now + 10000001, false));
    assert(ota_session_restart_ready(now + 15000001, false));
    mock = false;
    vTaskResume(control);
    puts("SIM T7.03 TRANSFER OK");
}
