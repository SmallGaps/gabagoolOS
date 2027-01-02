/* Every position the R1's touch chip has, beside the stock driver. GPLv2+
 *
 * While the driver says a finger is down, and so the chip is awake, this
 * sends the read the driver sends at each interrupt, once a scan. Nothing
 * is ever written but the register's number. The bus takes one transfer at
 * a time, so neither reader can break into the other's. The driver still
 * decides when a finger lands and lifts, and its own positions stand in for
 * any scan missed here (button-devinput.c, trail_add).
 *
 * A failed read leaves the rest of that contact to the driver. Three with
 * few good ones between them leave all of them, until the next start. */
#include <fcntl.h>
#include <pthread.h>
#include <time.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <linux/i2c.h>
#include <linux/i2c-dev.h>
#include "touch-chip.h"

#ifndef CHIP_BUS
#define CHIP_BUS  "/dev/i2c-1"
#endif
#define CHIP_ADDR 0x15
#define SCAN      10900         /* us from scan to scan */
#define READY     900           /* into a scan: its position is there */
#define AGAIN     2200          /* not yet: look again this much later, */
#define TRIES     3             /* this often, before the scan brought nothing new */
#define FAILS     3

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t landed = PTHREAD_COND_INITIALIZER;
static bool started, finger;
static unsigned contact;                    /* counts landings */
static int64_t reported;                    /* the driver's latest report: when its scan was read */

static const char *warning;

void r1_touch_chip_fallback(const char *reason)
{
    __atomic_store_n(&warning, reason, __ATOMIC_RELAXED);
}

const char *r1_touch_chip_take_warning(void)
{
    return __atomic_exchange_n(&warning, NULL, __ATOMIC_RELAXED);
}

static int64_t now_us(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (int64_t)t.tv_sec * 1000000 + t.tv_nsec / 1000;
}
static void wait_until(int64_t us)
{
    for (int64_t left; (left = us - now_us()) > 0; )
        usleep(left < 100000 ? left : 100000);
}

static bool chip_read(int fd, unsigned char out[9])
{
    unsigned char reg = 0;
    struct i2c_msg msg[2] = {
        { .addr = CHIP_ADDR, .flags = 0, .len = 1, .buf = &reg },
        { .addr = CHIP_ADDR, .flags = I2C_M_RD, .len = 9, .buf = out },
    };
    struct i2c_rdwr_ioctl_data both = { .msgs = msg, .nmsgs = 2 };
    return ioctl(fd, I2C_RDWR, &both) == 2;
}

/* One contact, scan by scan, to its lift or a failed read (false). */
static bool chip_follow(int fd, unsigned id, int64_t scan, unsigned *reads)
{
    int px = -1, py = -1, still = 0;
    for (;;)
    {
        bool fresh = false;
        int x = px, y = py;
        scan += SCAN;
        for (int i = 0; i < (still > 2 ? 1 : TRIES) && !fresh; i++)
        {
            wait_until(scan + READY + i * AGAIN);
            pthread_mutex_lock(&lock);
            bool ours = finger && contact == id;
            pthread_mutex_unlock(&lock);
            if (!ours) return true;
            unsigned char b[9];
            int64_t from = now_us();
            (*reads)++;
            if (!chip_read(fd, b)) return false;
            /* Lifting, or a second finger: the driver's to tell. */
            if ((b[2] & 15) != 1 || b[3] >> 6 == 1) return true;
            x = (b[3] & 15) << 8 | b[4];
            y = (b[5] & 15) << 8 | b[6];
            fresh = x != px || y != py;
            if (fresh && i) scan = from - READY;    /* later than thought */
        }
        /* A finger at rest is worth telling once, two scans in. One scan
         * without news can be the chip's own hiccup in a fast swipe. */
        still = fresh ? 0 : still + 1;
        if (fresh || still == 2)
            button_touch_trail_chip(x, y, scan / 1000);
        px = x; py = y;
        /* Keep step with the driver's interrupts, and catch up after a
         * long wait for the processor. */
        pthread_mutex_lock(&lock);
        int64_t at = reported;
        pthread_mutex_unlock(&lock);
        int64_t off = (at - scan) % SCAN;
        if (off > SCAN / 2) off -= SCAN;
        if (off < -SCAN / 2) off += SCAN;
        scan += off;
        int64_t behind = now_us() - scan - READY;
        if (behind > SCAN) scan += behind / SCAN * SCAN;
    }
}

static void *chip_main(void *arg)
{
    (void)arg;
    int fd = open(CHIP_BUS, O_RDWR | O_CLOEXEC);
    if (fd < 0)
    {
        r1_touch_chip_fallback("controller unavailable");
        return NULL;
    }
    /* a moment's work each scan, worth little if it waits for a frame */
    setpriority(PRIO_PROCESS, (id_t)syscall(SYS_gettid), -8);
    unsigned seen = 0, fails = 0;
    unsigned reads = 0;
    pthread_mutex_lock(&lock);
    while (fails < FAILS)
    {
        while (!finger || contact == seen) pthread_cond_wait(&landed, &lock);
        seen = contact;
        int64_t scan = reported;
        pthread_mutex_unlock(&lock);
        if (!chip_follow(fd, seen, scan, &reads))
        {
            /* Allow an occasional failure after a long run of good reads. */
            fails = reads > 1000 ? 1 : fails + 1;
            reads = 0;
        }
        pthread_mutex_lock(&lock);
    }
    pthread_mutex_unlock(&lock);
    close(fd);
    r1_touch_chip_fallback("repeated read failures");
    return NULL;
}

void r1_touch_chip_start(void)
{
    pthread_t t;
    pthread_attr_t a;
    pthread_mutex_lock(&lock);
    bool had = started;
    started = true;
    pthread_mutex_unlock(&lock);
    if (had) return;
    int err = pthread_attr_init(&a);
    if (!err)
    {
        err = pthread_attr_setstacksize(&a, 128 * 1024);
        if (!err) err = pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
        if (!err) err = pthread_create(&t, &a, chip_main, NULL);
        pthread_attr_destroy(&a);
    }
    if (err) r1_touch_chip_fallback("reader startup failed");
}

/* The input reader, at each of the driver's reports and at the lift.
 * 'us' is the report's own time, on the monotonic clock. */
void r1_touch_chip_report(bool down, int64_t us)
{
    pthread_mutex_lock(&lock);
    if (down) reported = us;
    if (down && !finger) { contact++; pthread_cond_signal(&landed); }
    finger = down;
    pthread_mutex_unlock(&lock);
}
