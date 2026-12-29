// Doar pentru simulare. La legare interceptăm trimiterea și verificăm cadrul primit.
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "clock_io.h"
#include "clock_core.h"
void check_pages(void);

static void check_clock(void)
{
    clock_core_t c;
    clock_core_init(&c);
    for (unsigned i = 0; i < 8; ++i) {
        uint8_t want[4] = {0};
        want[i % 4] = 0x80;
        for (unsigned j = 0; j < 2; ++j) {
            clock_core_step(&c, i * 250000 + j * 249999, NULL, false);
            assert(!memcmp(c.frame.segments, want, 4) && !c.frame.separator_pct);
        }
    }
    const uint8_t times[][6] = {
        {4,23,0,0x66,0x5b,0x4f}, {7,5,0,7,0x3f,0x6d},
        {10,0,6,0x3f,0x3f,0x3f}, {23,59,0x5b,0x4f,0x6d,0x6f},
        {0,0,0,0x3f,0x3f,0x3f}
    };
    struct tm t = {0};
    for (unsigned i = 0; i < sizeof(times)/sizeof(times[0]); ++i) {
        t.tm_hour = times[i][0];
        t.tm_min = times[i][1];
        clock_core_step(&c, 0, &t, true);
        assert(!memcmp(c.frame.segments, times[i]+2, 4));
    }
    for (unsigned i = 0; i < 20; ++i) {
        clock_core_step(&c, i * 500000, &t, true);
        assert(c.frame.separator_pct == (i % 2 ? 0 : brightness_defaults.separator_min));
    }
    clock_core_step(&c, 0, &t, false);
    assert(!c.frame.separator_pct && c.frame.segments[1] == 0xbf);
    const uint8_t codes[][2] = {
        {6,119},{113,121},{84,119},{119,115},{84,110},{6,62},
        {30,56},{119,62},{109,121},{63,57},{84,63},{94,121}
    };
    assert(clock_core_select(&c, CLOCK_PAGE_DATE));
    t.tm_mday = 5;
    for (t.tm_mon = 0; t.tm_mon < 12; ++t.tm_mon) {
        clock_core_step(&c, 0, &t, true);
        assert(!c.frame.separator_pct && !c.frame.segments[0] && c.frame.segments[1] == 0x6d);
        assert(!memcmp(c.frame.segments + 2, codes[t.tm_mon], 2));
    }
    t.tm_mon = 2;
    t.tm_mday = 9;
    clock_core_step(&c, 0, &t, true);
    assert(!memcmp(c.frame.segments, (uint8_t[]){0,0x6f,0x54,0x77}, 4));
    t.tm_mday++;
    clock_core_step(&c, 0, &t, true);
    assert(!memcmp(c.frame.segments, (uint8_t[]){6,0x3f,0x54,0x77}, 4));
    puts("SIM T1.08 OK");
}
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

#ifdef NDEBUG
#error "Proba de coadă necesită aserțiuni active."
#endif

static const output_frame_t latest = {
    .segments = {0x81, 0x42, 0x24, 0x18},
    .brightness = 15,
    .separator_pct = 73,
    .buzzer_on = true,
    .buzzer_until_us = 5000000000LL,
};

// Secvența de atelier există exclusiv în imaginea temporară de simulare.
static void check_display_ram(void)
{
    const uint8_t offsets[] = {6, 4, 2, 0};
    const uint16_t masks[] = {0x008, 0x010, 0x020, 0x040, 0x080, 0x100, 0x200, 0x400};
    uint8_t ram[HT16K33_RAM_BYTES];
    for (unsigned digit = 0; digit < 4; ++digit) {
        for (unsigned pattern = 0; pattern < 256; ++pattern) {
            uint8_t segments[4] = {0};
            uint8_t expected[HT16K33_RAM_BYTES] = {0};
            segments[digit] = pattern;
            for (unsigned bit = 0; bit < 8; ++bit) {
                if (pattern & (1U << bit)) {
                    expected[offsets[digit]] |= (uint8_t)masks[bit];
                    expected[offsets[digit] + 1] |= masks[bit] >> 8;
                }
            }
            memset(ram, 0xff, sizeof(ram));
            display_encode(segments, ram);
            assert(memcmp(ram, expected, sizeof(ram)) == 0);
        }
    }
    display_encode((uint8_t[]){0x7f, 0, 0, 0}, ram);
    assert(ram[6] == 0xf8 && ram[7] == 0x03);
    display_encode((uint8_t[]){0x80, 0, 0, 0}, ram);
    assert(ram[6] == 0x00 && ram[7] == 0x04);
    puts("SIM T1.05 OK");
}

static void check_equal(const output_frame_t *a, const output_frame_t *b)
{
    assert(memcmp(a->segments, b->segments, sizeof(a->segments)) == 0);
    assert(a->brightness == b->brightness);
    assert(a->separator_pct == b->separator_pct);
    assert(a->buzzer_on == b->buzzer_on);
    assert(a->buzzer_until_us == b->buzzer_until_us);
    assert(a->ota_generation == b->ota_generation);
}

BaseType_t __real_xQueueGenericSend(QueueHandle_t, const void *, TickType_t, BaseType_t);

BaseType_t __wrap_xQueueGenericSend(QueueHandle_t queue, const void *item,
                                    TickType_t wait, BaseType_t position)
{
    if (position != queueOVERWRITE || strcmp(pcTaskGetName(NULL), "control_task") != 0) {
        return __real_xQueueGenericSend(queue, item, wait, position);
    }

    // Prioritatea control_task este mai mare. Toate cele trei scrieri preced prima citire.
    static unsigned sends;
    if (sends++) return pdPASS;
    check_equal(item, &(output_frame_t){.segments = {0x80}});
    assert(wait == 0 && uxQueueSpacesAvailable(queue) == 1);
    assert(__real_xQueueGenericSend(queue, item, wait, position) == pdPASS);
    output_frame_t frame = {.segments = {1, 2, 3, 4}, .brightness = 5, .separator_pct = 20};
    assert(__real_xQueueGenericSend(queue, &frame, wait, position) == pdPASS);
    frame = latest;
    assert(__real_xQueueGenericSend(queue, &frame, wait, position) == pdPASS);
    memset(&frame, 0, sizeof(frame));
    assert(uxQueueMessagesWaiting(queue) == 1 && uxQueueSpacesAvailable(queue) == 0);
    return pdPASS;
}

bool __real_clock_io_apply(clock_io_t *, const output_frame_t *, int64_t);

bool __wrap_clock_io_apply(clock_io_t *io, const output_frame_t *frame, int64_t now_us)
{
    static unsigned receives;
    assert(++receives == 1);
    assert(strcmp(pcTaskGetName(NULL), "io_task") == 0);
    check_equal(frame, &latest);
    assert(__real_clock_io_apply(io, frame, now_us));
    check_equal(&io->current, &latest);
    const uint8_t expected[HT16K33_RAM_BYTES] = {0xc0, 0, 0x20, 1, 0x10, 2, 0x08, 4};
    assert(memcmp(io->display_ram, expected, sizeof(expected)) == 0);
    check_display_ram();
    check_clock();
    check_pages();

    // Probe locale pe o copie, cu timp injectat.
    clock_io_t test = *io;
    output_frame_t invalid = latest;
    invalid.brightness = 16;
    assert(!__real_clock_io_apply(&test, &invalid, now_us));
    invalid = latest;
    invalid.separator_pct = 101;
    assert(!__real_clock_io_apply(&test, &invalid, now_us));
    check_equal(&test.current, &latest);
    assert(memcmp(test.display_ram, expected, sizeof(expected)) == 0);
    clock_io_expire_buzzer(&test, latest.buzzer_until_us - 1);
    check_equal(&test.current, &latest);
    clock_io_expire_buzzer(&test, latest.buzzer_until_us);
    assert(!test.current.buzzer_on && test.current.buzzer_until_us == 0);
    assert(__real_clock_io_apply(&test, &latest, latest.buzzer_until_us + 1));
    assert(!test.current.buzzer_on && test.current.buzzer_until_us == 0);
    puts("SIM T1.01 OK");
    // Lăsăm ieșirile în repaus.
    clock_io_init(io);
    return true;
}
