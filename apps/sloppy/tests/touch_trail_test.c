/* R1 touch history: two position sources, a 64-slot ring and a slow UI.
 * Run with run-touch-trail-test.sh, optionally under ThreadSanitizer. */
#include <assert.h>
#include <limits.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define TOUCH_FD 1
#define R1_TOUCH_CHIP
struct input_event { struct { long tv_sec, tv_usec; } time; };
static int _last_x = 144, _last_y;
static const bool touch_monotonic = true;
static void r1_touch_chip_report(bool down, int64_t us) { (void)down; (void)us; }
static int touchscreen_to_pixels(int x, int y, int *p) { *p = (x << 16) | y; return 1; }
#include "trail.inc"

static void report(bool down, int y, uint32_t ms)
{
    struct input_event e = { { ms / 1000, ms % 1000 * 1000 } };
    _last_y = y;
    trail_push(TOUCH_FD, down, &e);
}

/* Each position encodes its timestamp. Missing old samples is allowed,
 * but the fields of a returned sample must always belong together. */
enum { REPORTS = 200000 };
static atomic_bool finished;
static void *produce(void *unused)
{
    (void)unused;
    report(true, 0, 0);
    for (unsigned i = 1; i < REPORTS; i++)
    {
        if (i % 2) assert(button_touch_trail_chip(144, i % 800, i * 11));
        else report(true, i % 800, i * 11);
    }
    report(false, 0, REPORTS * 11);
    atomic_store(&finished, true);
    return NULL;
}

int main(void)
{
    int pos;
    uint32_t ms;
    unsigned at = trail_n = UINT_MAX - 1;
    report(true, 101, UINT32_MAX - 9);
    assert(!button_touch_trail_chip(144, 101, UINT32_MAX - 7));
    assert(button_touch_trail_chip(144, 102, 1));
    report(true, 102, 2);  /* same scan, driver arrived second */
    report(false, 0, 0);   /* an early lift cannot predate the last position */
    assert(button_touch_trail(&at, &pos) == 1 && (pos & 65535) == 101);
    assert(button_touch_trail_timed(&at, &pos, &ms) == 1 && ms == 1 && (pos & 65535) == 102);
    assert(button_touch_trail_timed(&at, &pos, &ms) == 0 && ms == 1);
    assert(button_touch_trail(&at, &pos) == -1);
    report(true, 300, 42);
    trail_cancel();
    assert(!button_touch_trail_chip(144, 310, 53));
    assert(button_touch_trail(&at, &pos) == 1 && (pos & 65535) == 300);
    assert(button_touch_trail(&at, &pos) == -1);

    unsigned first = at, end = first + REPORTS + 1;
    pthread_t writer;
    assert(pthread_create(&writer, NULL, produce, NULL) == 0);
    for (;;)
    {
        /* The UI checks for new input before asking for a sample. */
        bool done = atomic_load(&finished);
        if (at == button_touch_trail_end())
        {
            if (done) break;
            continue;
        }
        int down = button_touch_trail_timed(&at, &pos, &ms);
        assert(down >= 0);
        unsigned i = at - first - 1;
        assert(ms == i * 11 && down == (i < REPORTS));
        assert((pos & 65535) == (down ? i % 800 : 0));
    }
    assert(pthread_join(writer, NULL) == 0);
    assert(at == end);
    /* A separate reader that missed the entire contact gets just the tail. */
    at = first;
    assert(button_touch_trail_timed(&at, &pos, &ms) == 1);
    assert(at == end - TOUCH_TRAIL + 1 && ms == (REPORTS + 1 - TOUCH_TRAIL) * 11);
    puts("PASS: R1 touch history, duplicate scans, wraparound, cancellation and concurrent overrun");
    return 0;
}
