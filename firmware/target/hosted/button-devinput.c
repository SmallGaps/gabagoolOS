/***************************************************************************
 *             __________               __   ___
 *   Open      \______   \ ____   ____ |  | _\_ |__   _______  ___
 *   Source     |       _//  _ \_/ ___\|  |/ /| __ \ /  _ \  \/  /
 *   Jukebox    |    |   (  <_> )  \___|    < | \_\ (  <_> > <  <
 *   Firmware   |____|_  /\____/ \___  >__|_ \|___  /\____/__/\_ \
 *                     \/            \/     \/    \/            \/
 *
 * Copyright (C) 2017 Marcin Bukat
 * Copyright (C) 2020 Solomon Peachy

 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This software is distributed on an "AS IS" basis, WITHOUT WARRANTY OF ANY
 * KIND, either express or implied.
 *
 ****************************************************************************/
#include <poll.h>
#include <errno.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <linux/input.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <string.h>
#include <stdlib.h>

#include "kernel.h"
#include "sysfs.h"
#include "button.h"
#include "panic.h"

#ifdef HAVE_SCROLLWHEEL
#include "powermgmt.h"
#if defined(HAVE_BACKLIGHT) || defined(HAVE_BUTTON_LIGHT)
#include "backlight.h"
#endif
#endif /* HAVE_SCROLLWHEEL */
#ifdef BUTTON_TOUCH_WAKES
#include "backlight.h"
#endif

/* TODO:  HAVE_SCROLLWHEEL is a hack.  Instead of posting the exact number
   of clicks, instead do it similar to the ipod clickwheel and post
   the wheel angular velocity (degrees per second)

   * Track the relative position  (ie based on click events)
   * Use WHEELCLICKS_PER_ROTATION to convert clicks to angular distance
   * Compute to angular velocity (degrees per second)

 */
#define NR_POLL_DESC    5

#if defined(HIBY_R1) && !defined(BOOTLOADER) && !defined(SIMULATOR)
#define R1_TOUCH_CHIP
#include "touch-chip.h"
#include <pthread.h>
#include <time.h>

#define TOUCH_FD 1 /* hyn_ts, see button-r1.c */
static bool touch_monotonic;

static bool touch_clock_open(int fd)
{
#ifdef EVIOCSCLOCKID
    int clock_id = CLOCK_MONOTONIC;
    return ioctl(fd, EVIOCSCLOCKID, &clock_id) == 0;
#else
    (void)fd;
    return false;
#endif
}
#endif

static int num_devices = 0;
static struct pollfd poll_fds[NR_POLL_DESC];

bool button_add_input_device(int i)
{
    int fd = poll_fds[i].fd;
    if (fd >= 0)
        close(fd);

    char path[32];
    snprintf(path, sizeof(path), "/dev/input/event%d", i);
    fd = open(path, O_RDONLY | O_CLOEXEC | O_NONBLOCK);
    poll_fds[i].fd = fd >= 0 ? fd : -1;
    if(fd >= 0)
    {
#ifdef R1_TOUCH_CHIP
        if (i == TOUCH_FD) {
            touch_monotonic = touch_clock_open(fd);
            if (!touch_monotonic) r1_touch_chip_fallback("input clock unavailable");
        }
#endif
        poll_fds[i].events = POLLIN;
        poll_fds[i].revents = 0;
        if (num_devices <= i)
            num_devices = i + 1;
    }
    return fd >= 0;
}

bool button_input_device_open(int i)
{
    return poll_fds[i].fd >= 0;
}

void button_init_device(void)
{
    for(int i = 0; i < NR_POLL_DESC; i++)
    {
        poll_fds[i].fd = -1;
        button_add_input_device(i);
    }
}

#if defined(HAVE_HIBY_BLUETOOTH) && !defined(BOOTLOADER) && !defined(SIMULATOR)
void hiby_debug_log(const char *format, ...);
#define INPUT_LOG(...) hiby_debug_log(__VA_ARGS__)
#else
#define INPUT_LOG(...) do { } while (0)
#endif
/* A built-in device (keys, touchscreen) closed on an error is opened
 * again: closed for good, it left the player with no touch or keys until a
 * reboot, the screen going dark under a game nobody could steer any more
 * (a test R1, Nov 10). The Bluetooth remote's own slot has its own tries. */
#define BUILTIN_INPUTS 4
static unsigned input_lost;              /* built-in slots closed on an error */
static long input_retry_at;

void button_remove_input_device(int i)
{
    int fd = poll_fds[i].fd;
    if (fd < 0)
        return;

    if (i == num_devices - 1)
        num_devices = i;

    close(fd);
    poll_fds[i].fd = -1;
}

void button_close_device(void)
{
    num_devices = 0;
    /* close descriptors */
    for(int i = 0; i < NR_POLL_DESC; i++)
    {
        button_remove_input_device(i);
    }
}

#ifdef BUTTON_DELAY_RELEASE
static int button_delay_release = 0;
static int delay_tick = 0;
#endif

#ifdef HAVE_TOUCHSCREEN
/* Last known touchscreen coordinates. */
static int _last_x = 0;
static int _last_y = 0;

/* Last known touchscreen state. */
static enum
{
    TOUCHSCREEN_STATE_UNKNOWN = 0,
    TOUCHSCREEN_STATE_UP,
    TOUCHSCREEN_STATE_DOWN
} _last_touch_state = TOUCHSCREEN_STATE_UNKNOWN;

// XXX ... figure out what is standard.
#define EVENT_VALUE_TOUCHSCREEN_PRESS    1
#define EVENT_VALUE_TOUCHSCREEN_RELEASE -1

static int ts_enabled = 1;

void touchscreen_enable_device(bool en)
{
    ts_enabled = en;
}

/*
 * Previously ABS_MT_TRACKING_ID events were used for tracking _last_touch_state, however this doesn't work great on some touchscreens
 * _last_touch_state probably shouldn't be updated here tbh, but I don't want to refactor this code anymore.
 *
 * So we're using a fake event that is called on BUTTON_TOUCH. This will break any touchscreens which don't have this enabled. (Sorry!)
 */
#define ABS_FAKE_PRESSED 0x1337

static bool handle_touchscreen_event(__u16 code, __s32 value)
{
    bool read_more = false;

    switch(code)
    {
        case ABS_X:
        case ABS_MT_POSITION_X:
        {
            _last_x = value;

            /* x -> next will be y. */
            read_more = true;

            break;
        }

        case ABS_Y:
        case ABS_MT_POSITION_Y:
        {
            _last_y = value;
            break;
        }

        case ABS_FAKE_PRESSED:
        {
            if(value == EVENT_VALUE_TOUCHSCREEN_PRESS)
            {
                _last_touch_state = TOUCHSCREEN_STATE_DOWN;

                /* Press -> next will be x. */
                read_more = true;
            }
            else
            {
                _last_touch_state = TOUCHSCREEN_STATE_UP;
            }
            break;
        }
    }

    return read_more;
}

/* Every sample of a contact in order, not only where it ended up: the
 * loop below drains all waiting events at once, and a quick flick that
 * went down and up between two reads (a game frame on the R1 takes
 * 50-90 ms) left nothing at all; Snake missed swipes (a test R1, Nov 12).
 * One sample per SYN_REPORT while down, and one at the lift. */
#define TOUCH_TRAIL 64
static int trail_pos[TOUCH_TRAIL];
static bool trail_down[TOUCH_TRAIL];
static uint32_t trail_ms[TOUCH_TRAIL];
static unsigned trail_n;
static void trail_put(bool down, int x, int y, uint32_t ms)
{
    int pos = 0;
    if (!touchscreen_to_pixels(x, y, &pos))
        return;
    unsigned n = __atomic_load_n(&trail_n, __ATOMIC_RELAXED);
    unsigned i = n % TOUCH_TRAIL;
    trail_pos[i] = pos;
    trail_down[i] = down;
    trail_ms[i] = ms;
    __atomic_store_n(&trail_n, n + 1, __ATOMIC_RELEASE);
}
#ifdef R1_TOUCH_CHIP
/* Two readers fill the R1's trail (hiby/r1/touch-chip.c). The scans are 11 ms
 * apart and both know when each one was: whoever brings one first is
 * believed, and it never counts twice. A contact starts and ends with the
 * driver's word. */
#define SAME_SCAN 5
static pthread_mutex_t trail_lock = PTHREAD_MUTEX_INITIALIZER;
static bool trail_contact;
static uint32_t trail_last;
static bool trail_add(bool chip, bool down, int x, int y, uint32_t ms)
{
    pthread_mutex_lock(&trail_lock);
    bool more = down && trail_contact, add = more ? (int32_t)(ms - trail_last) > SAME_SCAN : !chip;
    if (add)
    {
        /* a lift is never older than the last position */
        if (!down && trail_contact && (int32_t)(ms - trail_last) < 0) ms = trail_last;
        trail_put(down, x, y, ms);
        trail_contact = down;
        trail_last = ms;
    }
    pthread_mutex_unlock(&trail_lock);
    return add;
}
/* A hardware key ends a contact with no lift, here or later. The finger is
 * still on the glass, but what it does now belongs to nobody. */
static void trail_cancel(void)
{
    pthread_mutex_lock(&trail_lock);
    bool had = trail_contact;
    trail_contact = false;
    pthread_mutex_unlock(&trail_lock);
    if (had) r1_touch_chip_report(false, 0);
}
bool button_touch_trail_chip(int x, int y, uint32_t ms) { return trail_add(true, true, x, y, ms); }
#endif
static void trail_push(int device, bool down, const struct input_event *event)
{
    /* Queued reports keep their kernel timestamps, even in a batch. */
    uint32_t ms = (uint32_t)event->time.tv_sec * 1000u + event->time.tv_usec / 1000;
#ifdef R1_TOUCH_CHIP
    trail_add(false, down, _last_x, _last_y, ms);
    if (device == TOUCH_FD && touch_monotonic)
        r1_touch_chip_report(down, (int64_t)event->time.tv_sec * 1000000 + event->time.tv_usec);
#else
    (void)device;
    trail_put(down, _last_x, _last_y, ms);
#endif
}
unsigned button_touch_trail_end(void)
{
    return __atomic_load_n(&trail_n, __ATOMIC_ACQUIRE);
}
/* the next sample after *at: 1 down, 0 the lift, -1 none left */
int button_touch_trail_timed(unsigned *at, int *pos, uint32_t *ms)
{
    int down = -1;
#ifdef R1_TOUCH_CHIP
    /* The end index publishes a new sample, but a producer can lap a
     * slow reader. Keep the selected slot intact until all fields are copied. */
    pthread_mutex_lock(&trail_lock);
#endif
    unsigned n = button_touch_trail_end();
    if (n - *at > TOUCH_TRAIL)
        *at = n - TOUCH_TRAIL;
    if (*at != n)
    {
        unsigned i = (*at)++ % TOUCH_TRAIL;
        *pos = trail_pos[i];
        if (ms) *ms = trail_ms[i];
        down = trail_down[i];
    }
#ifdef R1_TOUCH_CHIP
    pthread_mutex_unlock(&trail_lock);
#endif
    return down;
}
int button_touch_trail(unsigned *at, int *pos)
{
    return button_touch_trail_timed(at, pos, NULL);
}
#endif

#ifdef HAVE_BUTTON_DATA
#define BDATA int *data
#else
#define BDATA void
#endif
int button_read_device(BDATA)
{
    static int button_bitmap = 0;
#ifdef BUTTON_TOUCH_WAKES
    /* the last tap was eaten to wake the screen */
    static bool touch_wake_swallowed = false;
#endif
    struct input_event event;

#if defined(HAVE_BUTTON_DATA) && !defined(HAVE_TOUCHSCREEN)
    (void)data;
#endif

#ifdef HAVE_SCROLLWHEEL
    int wheel_ticks = 0;
#endif

#ifdef BUTTON_DELAY_RELEASE
    /* First de-assert delayed-release buttons */
    if (button_delay_release && current_tick >= delay_tick)
    {
        button_bitmap &= ~button_delay_release;
        button_delay_release = 0;
    }
#endif

    /* check if there are any events pending and process them */
    while(poll(poll_fds, num_devices, 0)) {
        for(int i = 0; i < num_devices; i++) {
            /* read only if non-blocking */
            if(poll_fds[i].revents & POLLIN) {
                int size = read(poll_fds[i].fd, &event, sizeof(event));
                if(size == (int)sizeof(event)) {
                    switch(event.type) {
                    case EV_KEY: {
#ifdef BUTTON_TOUCH_WAKES
                        /* A tap on a dimmed or dark screen wakes it and goes
                         * no further. The release finds it lit and only
                         * marks the touch as up.
                         *
                         * Only ever one tap in a row: if the screen still
                         * reads dark on the next tap, something is keeping
                         * it from coming back and swallowing again would
                         * leave the touchscreen dead until a reboot. Let the
                         * tap through instead. */
                        if (event.code == BTN_TOUCH && event.value)
                        {
                            bool dark = !is_backlight_lit();
                            /* Input locked: the screen stays dark and the
                             * tap goes nowhere. Getting back in is a key
                             * combo, which the physical path still sees. */
                            if (dark && !button_touch_wake_enabled())
                                break;
                            if (dark && !touch_wake_swallowed)
                            {
                                touch_wake_swallowed = true;
                                backlight_wake();
                                break;
                            }
                            touch_wake_swallowed = false;
                        }
#endif
#ifdef BUTTON_NEED_DEV_INPUT_ID
                        int bmap = button_map_with_id(event.code, i);
#else
                        /* map linux event code to rockbox button bitmap */
                        int bmap = button_map(event.code);
#endif
                        
                        /* event.value == 0x10000 means press
                         * event.value == 0 means release
                         */
                        if(event.value) {
#ifdef HAVE_SCROLLWHEEL
                            /* Filter out wheel ticks */
                            if (bmap & BUTTON_SCROLL_BACK)
                                wheel_ticks--;
                            else if (bmap & BUTTON_SCROLL_FWD)
                                wheel_ticks++;
                            bmap &= ~(BUTTON_SCROLL_BACK|BUTTON_SCROLL_FWD);
#endif
#ifdef BUTTON_DELAY_RELEASE
                            bmap &= ~BUTTON_DELAY_RELEASE;
#endif
#if defined(HAVE_TOUCHSCREEN) && defined(BUTTON_TOUCH)
                            /* Some touchscreens give us actual touch/untouch as a "key" */
                            if (bmap & BUTTON_TOUCH) {
                                handle_touchscreen_event(ABS_FAKE_PRESSED, EVENT_VALUE_TOUCHSCREEN_PRESS);
                                bmap &= ~BUTTON_TOUCH;
                            }
                            else
                            {
                                reset_last_touch();
                                _last_touch_state = TOUCHSCREEN_STATE_UNKNOWN;
                            }
#endif
                            button_bitmap |= bmap;
                        } else {
#if defined(HAVE_TOUCHSCREEN) && defined(BUTTON_TOUCH)
                            /* Some touchscreens give us actual touch/untouch as a "key" */
                            if (bmap & BUTTON_TOUCH) {
                                if (_last_touch_state == TOUCHSCREEN_STATE_DOWN)
                                    trail_push(i, false, &event);
                                handle_touchscreen_event(ABS_FAKE_PRESSED, EVENT_VALUE_TOUCHSCREEN_RELEASE);
                                bmap &= ~BUTTON_TOUCH;
                            }
                            else
                            {
                                reset_last_touch();
                                _last_touch_state = TOUCHSCREEN_STATE_UNKNOWN;
                            }
#endif
#ifdef BUTTON_DELAY_RELEASE
                            /* Delay the release of any requested buttons */
                            if (bmap & BUTTON_DELAY_RELEASE) {
                                button_delay_release |= bmap & ~BUTTON_DELAY_RELEASE;
                                delay_tick = current_tick + HZ/20;
                                bmap = 0;
                            }
#endif
#ifdef HAVE_SCROLLWHEEL
                            /* Wheel gives us press+release back to back; ignore the release */
                            bmap &= ~(BUTTON_SCROLL_BACK|BUTTON_SCROLL_FWD);
#endif
                            button_bitmap &= ~bmap;
                        }
                        break;
                    }
#ifdef HAVE_TOUCHSCREEN
                    case EV_ABS: {
                        if (ts_enabled) {
                            handle_touchscreen_event(event.code, event.value);
                        } else {
                             /* If disabled... ignore */
                            _last_touch_state = TOUCHSCREEN_STATE_UNKNOWN;
                        }
                        break;
                    }
                    case EV_SYN:
                        if (event.code == SYN_REPORT && ts_enabled &&
                            _last_touch_state == TOUCHSCREEN_STATE_DOWN)
                            trail_push(i, true, &event);
                        break;
#endif
                    default:
                        /* Ignore other event types */
                        break;
                    }
                }
            }
            /* device was removed/disconnected — close it to stop poll returning POLLHUP forever */
            else if (poll_fds[i].revents & (POLLERR | POLLHUP)) {
                INPUT_LOG("input: event%d closed on an error (%s)", i,
                          poll_fds[i].revents & POLLHUP ? "hang-up" : "error");
                button_remove_input_device(i);
                if (i < BUILTIN_INPUTS) {
                    input_lost |= 1u << i;
                    input_retry_at = current_tick + HZ;
                }
            }
        }
    }

#ifdef HAVE_SCROLLWHEEL
    /* Reset backlight and poweroff timers */
    if (wheel_ticks) {
#ifdef HAVE_BACKLIGHT
        backlight_on();
#endif
#ifdef HAVE_BUTTON_LIGHT
        buttonlight_on();
#endif
        reset_poweroff_timer();
    }

    if (wheel_ticks > 0)
    {
        while (wheel_ticks-- > 0)
        {
            button_queue_post(BUTTON_SCROLL_FWD, 0);
        }
    }
    else if (wheel_ticks < 0)
    {
        while (wheel_ticks++ < 0)
        {
            button_queue_post(BUTTON_SCROLL_BACK, 0);
        }
    }
#endif /* HAVE_SCROLLWHEEL */

#ifdef R1_TOUCH_CHIP
    if (_last_touch_state != TOUCHSCREEN_STATE_DOWN || !ts_enabled)
        trail_cancel();
#endif

    if (input_lost && TIME_AFTER(current_tick, input_retry_at))
    {
        input_retry_at = current_tick + HZ;
        for (int i = 0; i < BUILTIN_INPUTS; i++)
            if ((input_lost & (1u << i)) && button_add_input_device(i))
            {
                input_lost &= ~(1u << i);
                INPUT_LOG("input: event%d open again", i);
            }
    }

#if defined(HIBY_R1) && !defined(SIMULATOR)
    /* Power held in our bitmap but not in the kernel's: its release was
     * lost (events dropped while we were behind, or the device went), and
     * the button driver's held-power backstop switched a test R1 off while
     * it was being used by touch (Nov 10). Asked once a second while it
     * reads held; a real hold is untouched. */
    if (button_bitmap & BUTTON_POWER)
    {
        static long next_check;
        if (TIME_AFTER(current_tick, next_check))
        {
            next_check = current_tick + HZ;
            bool down = false, asked = false;
            for (int i = 0; i < num_devices && !down; i++)
            {
                unsigned char keys[KEY_MAX / 8 + 1];
                if (poll_fds[i].fd < 0 ||
                    ioctl(poll_fds[i].fd, EVIOCGKEY(sizeof keys), keys) < 0)
                    continue;
                asked = true;
                down = keys[KEY_POWER / 8] & (1 << (KEY_POWER % 8));
            }
            if (asked && !down)
                button_bitmap &= ~BUTTON_POWER;
        }
    }
#endif

#ifdef HAVE_TOUCHSCREEN
    int touch = touchscreen_to_pixels(_last_x, _last_y, data);

    if(_last_touch_state == TOUCHSCREEN_STATE_DOWN)
    {
        return button_bitmap | touch;
    }
#endif

    return button_bitmap;
}
