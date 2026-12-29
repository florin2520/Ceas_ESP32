#include "clock_tasks.h"
#include "boot_check.h"

#include "clock_core.h"
#include "menu.h"
#include "alarm.h"
#include "connectivity.h"
#include "public_status.h"
#include "test_session.h"
#include "ota_session.h"
#include "ota_transfer.h"
#include "board.h"
#include "clock_io.h"
#include "sensors.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include <string.h>

static const char *const TAG = "clock";
enum {
    CONTROL_PRIORITY = 8,
    IO_PRIORITY = 7,
    TASK_STACK_BYTES = 4096,
    CONTROL_PERIOD_MS = 10,
};

typedef struct {
    sensor_sample_t temperature;
    light_sample_t light;
} samples_t;

static QueueHandle_t sample_q;
static QueueHandle_t job_q, result_q;

typedef enum { STORE_LOAD, STORE_SETTINGS, STORE_ALARM_MARK, STORE_ALARM_DISABLE, STORE_WEB_SETTINGS,
               STORE_RESET } storage_kind_t;

typedef struct {
    storage_kind_t kind;
    settings_t settings;
    alarm_occurrence_t occurrence;
} storage_job_t;

typedef struct {
    storage_kind_t kind;
    settings_t active;
    alarm_occurrence_t last_alarm;
    esp_err_t error;
} storage_result_t;

static esp_err_t request_reset(const settings_store_t *store, uint32_t revision)
{
    if (boot_check_in_progress() || ota_session_busy() || test_session_busy() ||
        connectivity_maintenance_blocked()) return ESP_ERR_INVALID_STATE;
    connectivity_set_maintenance_blocked(true);
    esp_err_t err = connectivity_reset_prepare(store, revision);
    if (err != ESP_OK) connectivity_set_maintenance_blocked(false);
    return err;
}

static void storage_task(void *arg)
{
    const char *name = "clock_settings";
    settings_store_t store;
    storage_result_t result;
    result.kind = STORE_LOAD;
    result.error = settings_store_load(&store, name);
    if (result.error == ESP_OK) {
        result.error = connectivity_reset_resume(&store, name);
        if (result.error != ESP_OK) {
            ESP_LOGE(TAG, "Recuperare P11 (%s)", esp_err_to_name(result.error));
            boot_check_report(BOOT_SETTINGS, result.error);
            vTaskDelete(NULL);
            return;
        }
    }
    boot_check_report(BOOT_SETTINGS, result.error != ESP_OK ? result.error :
                      store.writable && settings_valid(&store.active) ? ESP_OK : ESP_ERR_INVALID_STATE);
    result.active = store.active;
    result.last_alarm = store.last_alarm;
    connectivity_clock_publish(&store.active, store.writable);
    xQueueSend(result_q, &result, portMAX_DELAY);
    esp_err_t ota_err = ota_transfer_init();
    boot_check_report(BOOT_OTA_CHANNEL, ota_err);
    if (ota_err != ESP_OK) ESP_LOGW(TAG, "Canal OTA indisponibil (%s)", esp_err_to_name(ota_err));
    esp_err_t network_config_error;
    esp_err_t wifi_err = connectivity_start(&network_config_error);
    boot_check_report(BOOT_NETWORK, network_config_error);
    if (wifi_err != ESP_OK) {
        ESP_LOGW(TAG, "Configurare Wi-Fi indisponibila (%s)", esp_err_to_name(wifi_err));
    }
    for (;;) {
        boot_check_report(BOOT_STORAGE, ESP_OK);
        storage_job_t job;
        if (xQueueReceive(job_q, &job, ota_session_transferring() ? 0 : pdMS_TO_TICKS(50)) == pdTRUE) {
            result.kind = job.kind;
            if (job.kind == STORE_RESET) {
                result.error = request_reset(&store, job.settings.revision);
                if (result.error == ESP_OK) esp_restart();
                result.kind = STORE_SETTINGS;
            } else if (job.kind == STORE_ALARM_MARK)
                result.error = settings_store_mark_alarm(&store, name, &job.settings, job.occurrence);
            else if (job.kind == STORE_ALARM_DISABLE)
                result.error = settings_store_disable_alarm(&store, name, &job.settings);
            else
                result.error = settings_store_save(&store, name, &job.settings);
            result.active = store.active;
            result.last_alarm = store.last_alarm;
            connectivity_clock_publish(&store.active, store.writable);
            xQueueSend(result_q, &result, portMAX_DELAY);
        }
        settings_t draft;
        bool reset;
        if (connectivity_clock_take(&draft, &reset)) {
            result.kind = STORE_WEB_SETTINGS;
            result.error = reset ? request_reset(&store, draft.revision) : settings_store_save(&store, name, &draft);
            if (reset) {
                connectivity_clock_complete(&store.active, store.writable, result.error);
                if (result.error == ESP_OK) {
                    // Lăsăm pagina să citească rezultatul înainte de schimbarea IP.
                    vTaskDelay(pdMS_TO_TICKS(1500));
                    esp_restart();
                }
                continue;
            }
            result.active = store.active;
            result.last_alarm = store.last_alarm;
            xQueueSend(result_q, &result, portMAX_DELAY);
            connectivity_clock_complete(&store.active, store.writable, result.error);
        }
        ota_transfer_storage_poll();
        connectivity_storage_poll();
    }
}

static void sensor_task(void *arg)
{
    temperature_state_t state = {0};
    light_state_t light = {0};
    samples_t sample = {0};
    TickType_t wake = xTaskGetTickCount();
    for (;;) {
        const int64_t now = esp_timer_get_time();
        bool updated = sensors_poll(&state, now, &sample.temperature);
        if (light_poll(&light, now, &sample.light) || updated) {
            xQueueOverwrite(sample_q, &sample);
        }
        boot_check_report(BOOT_SENSOR, ESP_OK);
        xTaskDelayUntil(&wake, pdMS_TO_TICKS(50));
    }
}

static void control_task(void *arg)
{
    QueueHandle_t frame_q = arg;
    clock_core_t core;
    clock_core_init(&core);
    menu_t menu;
    menu_init(&menu);
    alarm_t alarm = {0};
    bool disable_pending = false;
    bool mark_pending = false;
    settings_t disable_program = {0};
    uint64_t suspended_at = 0;
    int64_t beep_until = 0;
    bool storage_ready = false;
    bool override_was_active = false;
    output_frame_t previous_override_frame = {0};
    samples_t samples = {0};
    buttons_t keys = {0};
    const esp_err_t buttons_err = board_buttons_init();
    boot_check_report(BOOT_BUTTONS, buttons_err);
    if (buttons_err != ESP_OK) {
        ESP_LOGW(TAG, "Butoane indisponibile (%s)", esp_err_to_name(buttons_err));
    }
    const int64_t start_us = esp_timer_get_time();
    int64_t last_temperature = 0, last_report = 0;
    int64_t next_status_us = 0;
    esp_err_t light_error = ESP_OK;
    TickType_t last_wake = xTaskGetTickCount();
    unsigned boot_cycles = 0;

    for (;;) {
        output_frame_t frame;
        const int64_t now = esp_timer_get_time();
        button_event_t event = BUTTON_NONE;
        storage_result_t result;
        if (result_q && xQueueReceive(result_q, &result, 0) == pdTRUE) {
            const bool success = result.error == ESP_OK;
            if (result.kind == STORE_ALARM_MARK) {
                if (mark_pending && alarm.state == ALARM_RINGING)
                    alarm.ring_started_us = now;
                mark_pending = false;
            }
            if (result.kind == STORE_LOAD || result.kind == STORE_SETTINGS) {
                menu_complete(&menu, &core, now, success, &result.active);
                if (success && result.kind == STORE_SETTINGS && menu.active.value[10])
                    beep_until = now + 100000;
            } else if (result.kind == STORE_WEB_SETTINGS && success) {
                // Copia locală își păstrează revizia. Salvarea ei va detecta conflictul.
                menu.active = result.active;
                const int16_t *v = menu.active.value;
                clock_core_set_durations(&core, (clock_durations_t){v[1], v[2], v[3]});
                if (core.light_known) clock_core_set_light(&core, core.light_anchor, menu_limits(&menu));
            } else if (result.kind == STORE_ALARM_DISABLE && success) {
                // Actualizarea automată a modului unic nu închide meniul suspendat.
                if (menu.code && menu.draft.revision == menu.active.revision) {
                    if (menu.draft.value[14] == menu.active.value[14])
                        menu.draft.value[14] = result.active.value[14];
                    menu.draft.revision = result.active.revision;
                }
                menu.active = result.active;
            }
            if (result.kind == STORE_LOAD || (success && result.kind != STORE_ALARM_MARK)) {
                if (alarm_configure(&alarm, &result.active, result.last_alarm)) {
                    disable_program = result.active;
                    disable_pending = true;
                }
            }
            connectivity_set_ntp_interval(menu.active.value[9]);
            storage_ready = true;
            clock_core_set_temperature(&core, samples.temperature.valid,
                                       samples.temperature.raw_sixteenths, menu.active.value[4]);
            if (success) ESP_LOGI(TAG, "NVS revizie %lu", (unsigned long)result.active.revision);
            else ESP_LOGW(TAG, "NVS (%s)", esp_err_to_name(result.error));
        }

        struct tm local;
        bool online;
        bool valid = connectivity_time_snapshot(&local, &online);
        unsigned alarm_events = alarm_update(&alarm, now, valid ? &local : NULL, ALARM_COMMAND_NONE);
        const bool alarm_input = alarm.state == ALARM_RINGING;
        const bool boot_testing = boot_check_in_progress();
        const bool maintenance_allowed = valid && online && storage_ready && !menu.code && !alarm_input && !boot_testing;
        bool ota_active = ota_session_poll(now, maintenance_allowed && buttons_err == ESP_OK && !test_session_busy());
        bool test_active = test_session_poll(now, maintenance_allowed && !ota_active, false);
        if (buttons_err == ESP_OK) {
            bool sw1, sw2;
            board_buttons_read(&sw1, &sw2);
            event = buttons_poll(&keys, now, sw1, sw2, alarm_input ? BUTTON_ALARM : ota_active ? BUTTON_OTA :
                                 test_active || boot_testing ? BUTTON_TEST : menu_mode(&menu));
            if (alarm_input) {
                alarm_command_t command = ALARM_COMMAND_NONE;
                if (event == BUTTON_ALARM_SNOOZE) command = ALARM_COMMAND_SNOOZE;
                if (event == BUTTON_ALARM_STOP) command = ALARM_COMMAND_STOP;
                alarm_events |= alarm_update(&alarm, now, valid ? &local : NULL, command);
                beep_until = 0;
                event = BUTTON_NONE;
            } else if (ota_active) {
                ota_session_buttons(now, keys.stable, keys.candidate);
                event = BUTTON_NONE;
                beep_until = 0;
            } else if (test_active) {
                if (keys.stable == 3 && now - keys.pressed_us >= 3000000)
                    test_active = test_session_poll(now, true, true);
                event = BUTTON_NONE;
                beep_until = 0;
            } else {
                buttons_apply_page(&core, event);
                if (event == BUTTON_WIFI) {
                    connectivity_request_setup();
                    if (menu.active.value[10]) beep_until = now + 100000;
                }
                if (valid && !menu.saving && menu.active.value[10] &&
                    (event == BUTTON_MANUAL || event == BUTTON_AUTO || event == BUTTON_NEXT ||
                     (event == BUTTON_INCREMENT && !keys.stable)))
                    beep_until = now + 50000;
            }
        }
        if (alarm_events & ALARM_EVENT_OCCURRENCE) {
            const storage_job_t mark = {.kind = STORE_ALARM_MARK, .settings = alarm.program,
                                        .occurrence = alarm.last};
            mark_pending = storage_ready && xQueueSend(job_q, &mark, 0) == pdTRUE;
            if (!mark_pending)
                ESP_LOGW(TAG, "Marcaj alarma NVS indisponibil");
            ESP_LOGI(TAG, "Alarma declansata");
        }
        if (alarm_events & ALARM_EVENT_DISABLE) {
            disable_program = alarm.program;
            disable_pending = true;
        }
        if (disable_pending && storage_ready) {
            const storage_job_t job = {.kind = STORE_ALARM_DISABLE, .settings = disable_program};
            if (xQueueSend(job_q, &job, 0) == pdTRUE) disable_pending = false;
        }
        const bool ringing = alarm.state == ALARM_RINGING;
        if (ringing) {
            if (!suspended_at) suspended_at = now;
            beep_until = 0;
        } else if (suspended_at) {
            const uint64_t duration = now - suspended_at;
            if (menu.code) {
                menu.activity_us += duration;
                if (menu.label_until) menu.label_until += duration;
                if (menu.error_until) menu.error_until += duration;
            }
            suspended_at = 0;
        }
        if (!alarm_input && !ringing && event == BUTTON_MENU && valid && menu.active.value[10])
            beep_until = now + 100000;
        if (!alarm_input && !ringing && menu_update(&menu, &core, now, event, keys.stable != 0)) {
            const storage_job_t job = {.kind = menu.reset_armed ? STORE_RESET : STORE_SETTINGS,
                                       .settings = menu.draft};
            if (!storage_ready || xQueueSend(job_q, &job, 0) != pdTRUE) {
                menu_complete(&menu, &core, now, false, &menu.active);
                ESP_LOGW(TAG, "Stocare indisponibila");
            }
        }
        if (sample_q && xQueueReceive(sample_q, &samples, 0) == pdTRUE) {
            const light_sample_t light = samples.light;
            if (light.error == ESP_OK) {
                clock_core_set_light(&core, light.filtered, menu_limits(&menu));
                if (!last_report || light_error != ESP_OK || light.timestamp_us - last_report >= 2000000) {
                    ESP_LOGI(TAG, "ADC %u, medie %u, cifre %u, tinta separator %u%%",
                             light.raw, light.filtered, core.frame.brightness, core.separator_on);
                    last_report = light.timestamp_us;
                }
            } else if (light.error != light_error) {
                ESP_LOGW(TAG, "ADC indisponibil (%s)", esp_err_to_name(light.error));
            }
            light_error = light.error;
        }
        if (samples.temperature.timestamp_us > last_temperature) {
            const sensor_sample_t sample = samples.temperature;
            last_temperature = sample.timestamp_us;

            clock_core_set_temperature(&core, sample.valid, sample.raw_sixteenths, menu.active.value[4]);
            if (sample.valid) {
                ESP_LOGI(TAG, "DS18B20 %d/16 C", (int)sample.raw_sixteenths);
            } else {
                ESP_LOGW(TAG, "DS18B20 %s, reîncercare în 10 s", esp_err_to_name(sample.error));
            }
        }
        core.alarm_active = alarm.state != ALARM_OFF;
        core.alarm_snoozed = alarm.state == ALARM_SNOOZED;
        core.alarm_ringing = ringing;
        core.alarm_ring_elapsed_us = ringing ? alarm.ring_started_us - start_us : 0;
        if (menu.code && !ringing) menu_render(&menu, &core, now);
        else clock_core_step(&core, now - start_us, valid ? &local : NULL, online);
        const int64_t sound_until = ringing ? (mark_pending ? 0 : alarm_sound_until(&alarm, now)) :
                                    beep_until > now ? beep_until : 0;
        clock_core_set_buzzer(&core, sound_until);
        bool send = clock_core_take_frame(&core, &frame);
        if (test_active) {
            frame = core.frame;
            test_active = test_session_step(now, keys.stable, buttons_err, menu.active.value[8],
                                            &samples.temperature, &samples.light, &frame);
        }
        if (ota_active && !ringing) {
            frame = core.frame;
            ota_active = ota_session_frame(now, &frame);
        } else if (ringing) ota_active = false;
        const bool override_active = test_active || ota_active;
        if (override_active) {
            send = !override_was_active || memcmp(frame.segments, previous_override_frame.segments, 4) ||
                   frame.brightness != previous_override_frame.brightness ||
                   frame.separator_pct != previous_override_frame.separator_pct ||
                   frame.buzzer_on != previous_override_frame.buzzer_on ||
                   frame.buzzer_until_us != previous_override_frame.buzzer_until_us ||
                   frame.ota_generation != previous_override_frame.ota_generation;
            previous_override_frame = frame;
        }
        if (override_was_active && !override_active) {
            frame = core.frame;
            send = true;
        }
        override_was_active = override_active;
        if (send) {
            // Coada de o poziție copiază tot cadrul, inclusiv la suprascriere.
            xQueueOverwrite(frame_q, &frame);
        }
        if (ota_session_restart_ready(now, ringing)) esp_restart();
        if (boot_testing && ++boot_cycles >= 3) boot_check_report(BOOT_CONTROL, ESP_OK);
        if (now >= next_status_us) {
            const control_status_t status = {
                .timestamp_us = now, .temperature = samples.temperature, .light = samples.light,
                .offset_tenths = menu.active.value[4], .separator_pct = core.separator_on,
                .alarm = alarm.state, .settings_ready = storage_ready,
            };
            status_publish_control(&status);
            next_status_us = now + 100000;
        }
        xTaskDelayUntil(&last_wake, pdMS_TO_TICKS(CONTROL_PERIOD_MS));
    }
}

static void io_task(void *arg)
{
    QueueHandle_t frame_q = arg;
    clock_io_t io;
    clock_io_init(&io);
    bool first_frame = true;

    for (;;) {
        output_frame_t frame;
        const TickType_t wait = io.current.buzzer_on || test_session_scan_ticket() ? 1 : pdMS_TO_TICKS(1000);
        if (xQueueReceive(frame_q, &frame, wait) == pdTRUE) {
            if (!clock_io_apply(&io, &frame, esp_timer_get_time())) {
                ESP_LOGW(TAG, "Cadru de ieșire invalid");
            } else if (first_frame) {
                ESP_LOGI(TAG, "Primul cadru primit de io_task (%u octeți)", (unsigned)sizeof(frame));
                first_frame = false;
            }
        }
        if (!first_frame) {
            clock_io_expire_buzzer(&io, esp_timer_get_time());
            clock_io_buzzer(io.current.buzzer_until_us);
            clock_io_separator(io.current.separator_pct);
            clock_io_poll_display(esp_timer_get_time(), &io);
            const display_status_t display = clock_io_display_status();
            status_publish_display(display);
            // Confirmă că bucla I/O a primit un cadru valid și a terminat o iterație.
            // Un periferic extern defect nu împiedică validarea firmware-ului.
            boot_check_report(BOOT_IO, ESP_OK);
            ota_session_displayed(&io.current, display.ready);
            uint32_t ticket = test_session_scan_ticket();
            if (ticket) test_session_publish_scan(clock_io_scan_step(ticket));
        }
        if (io.current.buzzer_on) {
            clock_io_expire_buzzer(&io, esp_timer_get_time());
            clock_io_buzzer(io.current.buzzer_until_us);
        }
    }
}

esp_err_t clock_tasks_start(void)
{
    QueueHandle_t frame_q = xQueueCreate(1, sizeof(output_frame_t));
    if (frame_q == NULL) {
        return ESP_ERR_NO_MEM;
    }

    // Consumatorul așteaptă pe coadă înainte ca producătorul să publice.
    TaskHandle_t io_handle;
    if (xTaskCreate(io_task, "io_task", TASK_STACK_BYTES, frame_q,
                    IO_PRIORITY, &io_handle) != pdPASS) {
        vQueueDelete(frame_q);
        return ESP_ERR_NO_MEM;
    }
    sample_q = xQueueCreate(1, sizeof(samples_t));
    job_q = xQueueCreate(4, sizeof(storage_job_t));
    result_q = xQueueCreate(4, sizeof(storage_result_t));
    TaskHandle_t storage_handle = NULL;
    if (!job_q || !result_q ||
        xTaskCreate(storage_task, "storage_task", 6144, NULL, 4, &storage_handle) != pdPASS) {
        if (job_q) vQueueDelete(job_q);
        if (result_q) vQueueDelete(result_q);
        job_q = result_q = NULL;
        ESP_LOGW(TAG, "Sarcina NVS indisponibila");
        boot_check_report(BOOT_STORAGE, ESP_ERR_NO_MEM);
    }
    if (xTaskCreate(control_task, "control_task", TASK_STACK_BYTES, frame_q,
                    CONTROL_PRIORITY, NULL) != pdPASS) {
        vTaskDelete(io_handle);
        if (storage_handle) vTaskDelete(storage_handle);
        if (job_q) vQueueDelete(job_q);
        if (result_q) vQueueDelete(result_q);
        if (sample_q) vQueueDelete(sample_q);
        vQueueDelete(frame_q);
        return ESP_ERR_NO_MEM;
    }
    if (!sample_q || xTaskCreate(sensor_task, "sensor_task", TASK_STACK_BYTES, NULL,
                                 5, NULL) != pdPASS) {
        ESP_LOGW(TAG, "Senzori indisponibili, memorie insuficientă");
        boot_check_report(BOOT_SENSOR, ESP_ERR_NO_MEM);
    }
    return ESP_OK;
}
