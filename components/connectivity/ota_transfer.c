#include "ota_transfer.h"
#include "esp_app_desc.h"
#include "esp_image_format.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "psa/crypto.h"
#include <stdatomic.h>
#include <string.h>

// Copierea blocurilor se face în coadă, fără pointeri către stiva HTTP.
typedef enum { OTA_BEGIN, OTA_WRITE, OTA_END } operation_t;
typedef struct {
    operation_t operation;
    uint32_t sequence;
    size_t size;
    uint8_t digest[OTA_DIGEST_BYTES];
    uint8_t data[OTA_CHUNK_BYTES];
} transfer_job_t;
typedef struct { uint32_t sequence; esp_err_t error; } transfer_reply_t;

static QueueHandle_t jobs, replies;
static transfer_job_t http_job, storage_job;
static uint32_t sequence;
static atomic_int abort_error;
static struct {
    const esp_partition_t *partition;
    esp_ota_handle_t handle;
    bool opened;
    size_t total, written;
    uint8_t digest[OTA_DIGEST_BYTES];
    psa_hash_operation_t hash;
    int64_t deadline_us;
} writer;

esp_err_t ota_transfer_init(void)
{
    jobs = xQueueCreate(1, sizeof(transfer_job_t));
    replies = xQueueCreate(1, sizeof(transfer_reply_t));
    if (jobs && replies) return ESP_OK;
    if (jobs) vQueueDelete(jobs);
    if (replies) vQueueDelete(replies);
    jobs = replies = NULL;
    return ESP_ERR_NO_MEM;
}

void ota_transfer_abort(esp_err_t error)
{
    if (ota_session_transferring()) atomic_store(&abort_error, error == ESP_OK ? ESP_FAIL : error);
}

static esp_err_t exchange(operation_t operation, const uint8_t *data, size_t length, const uint8_t *digest)
{
    if (!jobs || !ota_session_transferring()) return ESP_ERR_INVALID_STATE;
    http_job.operation = operation;
    http_job.sequence = ++sequence;
    http_job.size = length;
    if (data) memcpy(http_job.data, data, length);
    if (digest) memcpy(http_job.digest, digest, OTA_DIGEST_BYTES);
    if (xQueueSend(jobs, &http_job, pdMS_TO_TICKS(1000)) != pdTRUE) {
        ota_transfer_abort(ESP_ERR_TIMEOUT);
        return ESP_ERR_TIMEOUT;
    }
    const int64_t deadline = esp_timer_get_time() + 20000000;
    transfer_reply_t reply;
    do {
        if (xQueueReceive(replies, &reply, pdMS_TO_TICKS(100)) == pdTRUE && reply.sequence == sequence)
            return reply.error;
    } while (esp_timer_get_time() < deadline);
    ota_transfer_abort(ESP_ERR_TIMEOUT);
    return ESP_ERR_TIMEOUT;
}

esp_err_t ota_transfer_begin(const uint8_t ticket[OTA_TICKET_BYTES], size_t size,
                             const uint8_t digest[OTA_DIGEST_BYTES])
{
    if (!jobs || !ota_session_claim(ticket, size, digest, esp_timer_get_time())) return ESP_ERR_INVALID_STATE;
    return exchange(OTA_BEGIN, NULL, size, digest);
}

esp_err_t ota_transfer_write(const uint8_t *data, size_t length)
{
    if (!data || !length || length > OTA_CHUNK_BYTES) return ESP_ERR_INVALID_ARG;
    return exchange(OTA_WRITE, data, length, NULL);
}

esp_err_t ota_transfer_end(void)
{
    return exchange(OTA_END, NULL, 0, NULL);
}

static void cleanup(void)
{
    if (writer.opened) esp_ota_abort(writer.handle);
    psa_hash_abort(&writer.hash);
    memset(&writer, 0, sizeof(writer));
}

static esp_err_t prepare(size_t size, const uint8_t *digest)
{
    // O configurație fără verificarea semnăturii/rollback nu autorizează transferul.
#if !CONFIG_SECURE_SIGNED_ON_UPDATE_NO_SECURE_BOOT || !CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE
    return ESP_ERR_INVALID_STATE;
#endif
    const esp_partition_t *running = esp_ota_get_running_partition();
    const esp_partition_t *boot = esp_ota_get_boot_partition();
    const esp_partition_t *next = esp_ota_get_next_update_partition(NULL);
    esp_ota_img_states_t state;
    if (!running || !boot || !next || running->address != boot->address || running->address == next->address ||
        next->type != ESP_PARTITION_TYPE_APP ||
        (next->subtype != ESP_PARTITION_SUBTYPE_APP_OTA_0 && next->subtype != ESP_PARTITION_SUBTYPE_APP_OTA_1) ||
        size > next->size || size > OTA_MAX_IMAGE_BYTES) return ESP_ERR_INVALID_STATE;
    // În otadata trebuie să existe o versiune de bază confirmată înainte de a scrie slotul de rezervă.
    if (esp_ota_get_state_partition(running, &state) != ESP_OK || state != ESP_OTA_IMG_VALID)
        return ESP_ERR_INVALID_STATE;
    writer.partition = next;
    writer.total = size;
    memcpy(writer.digest, digest, OTA_DIGEST_BYTES);
    writer.hash = psa_hash_operation_init();
    if (psa_crypto_init() != PSA_SUCCESS || psa_hash_setup(&writer.hash, PSA_ALG_SHA_256) != PSA_SUCCESS)
        return ESP_FAIL;
    writer.deadline_us = esp_timer_get_time() + 10000000;
    return ESP_OK;
}

static bool header_valid(const uint8_t *data, size_t length)
{
    const size_t offset = sizeof(esp_image_header_t) + sizeof(esp_image_segment_header_t);
    if (length < offset + sizeof(esp_app_desc_t)) return false;
    esp_image_header_t header;
    esp_app_desc_t desc;
    memcpy(&header, data, sizeof(header));
    memcpy(&desc, data + offset, sizeof(desc));
    return header.magic == ESP_IMAGE_HEADER_MAGIC && header.chip_id == ESP_CHIP_ID_ESP32C3 &&
           header.spi_size == ESP_IMAGE_FLASH_SIZE_4MB && header.hash_appended == 1 &&
           header.segment_count > 0 && header.segment_count <= ESP_IMAGE_MAX_SEGMENTS &&
           desc.magic_word == ESP_APP_DESC_MAGIC_WORD &&
           !strncmp(desc.project_name, "Ceas_ESP32", sizeof(desc.project_name));
}

static esp_err_t write_block(const uint8_t *data, size_t length)
{
    if (!writer.partition || !length || length > writer.total - writer.written) return ESP_ERR_INVALID_SIZE;
    if (!writer.opened) {
        if (!header_valid(data, length)) return ESP_ERR_INVALID_ARG;
        // Abia după verificarea antetului se permite ștergerea incrementală a slotului inactiv.
        esp_err_t err = esp_ota_begin(writer.partition, OTA_WITH_SEQUENTIAL_WRITES, &writer.handle);
        if (err != ESP_OK) return err;
        writer.opened = true;
    }
    if (psa_hash_update(&writer.hash, data, length) != PSA_SUCCESS) return ESP_FAIL;
    esp_err_t err = esp_ota_write(writer.handle, data, length);
    if (err == ESP_OK) {
        writer.written += length;
        writer.deadline_us = esp_timer_get_time() + 10000000;
        ota_session_progress(writer.written);
    }
    return err;
}

static esp_err_t finish(void)
{
    if (!writer.opened || writer.written != writer.total) return ESP_ERR_INVALID_SIZE;
    ota_session_verifying();
    uint8_t actual[OTA_DIGEST_BYTES];
    size_t length = 0;
    if (psa_hash_finish(&writer.hash, actual, sizeof(actual), &length) != PSA_SUCCESS ||
        length != sizeof(actual) || memcmp(actual, writer.digest, sizeof(actual))) return ESP_ERR_INVALID_CRC;
    // esp_ota_end verifică inclusiv semnătura RSA în configurația aprobată D42.
    esp_err_t err = esp_ota_end(writer.handle);
    writer.opened = false;
    if (err != ESP_OK) return err;
    esp_image_metadata_t metadata = {0};
    const esp_partition_pos_t position = {.offset = writer.partition->address, .size = writer.total};
    // În ESP-IDF 6.0.3 verificarea RSA include în image_len și sectorul semnăturii.
    err = esp_image_verify(ESP_IMAGE_VERIFY, &position, &metadata);
    if (err != ESP_OK) {
        ESP_LOGE("ota_transfer", "Verificare imagine: %s", esp_err_to_name(err));
        return err;
    }
    if (metadata.image_len != writer.total) return ESP_ERR_INVALID_SIZE;
    err = atomic_load(&abort_error);
    if (err != ESP_OK) return err;
    err = esp_ota_set_boot_partition(writer.partition);
    if (err != ESP_OK) ESP_LOGE("ota_transfer", "Selectare slot: %s", esp_err_to_name(err));
    return err;
}

void ota_transfer_storage_poll(void)
{
    if (!jobs) return;
    esp_err_t err = atomic_exchange(&abort_error, ESP_OK);
    if (err == ESP_OK && writer.deadline_us && esp_timer_get_time() >= writer.deadline_us)
        err = ESP_ERR_TIMEOUT;
    if (err != ESP_OK) {
        cleanup();
        xQueueReset(jobs);
        ota_session_finish(err, esp_timer_get_time());
    }
    if (xQueueReceive(jobs, &storage_job, ota_session_transferring() ? pdMS_TO_TICKS(10) : 0) != pdTRUE) return;
    err = ESP_ERR_INVALID_STATE;
    if (ota_session_transferring()) {
        switch (storage_job.operation) {
        case OTA_BEGIN: err = prepare(storage_job.size, storage_job.digest); break;
        case OTA_WRITE: err = write_block(storage_job.data, storage_job.size); break;
        case OTA_END: err = finish(); break;
        }
        if (err != ESP_OK || storage_job.operation == OTA_END) {
            cleanup();
            ota_session_finish(err, esp_timer_get_time());
        }
    }
    const transfer_reply_t reply = {.sequence = storage_job.sequence, .error = err};
    xQueueOverwrite(replies, &reply);
}
