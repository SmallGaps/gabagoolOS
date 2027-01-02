/* Real asynchronous thumbnail reads. Two blocked FIFOs must not turn
 * the next request into file I/O on the UI thread. */
#include "sloppy_art.c"
const char *volatile sl_at_where;   /* the hang watchdog's breadcrumb, in sloppy.c */
#include <sys/time.h>
#include <stdio.h>
#undef open
#undef close
#undef read
#undef write
#undef mkdir
#undef remove
#undef rename
#undef lseek
#undef fsync
#undef assert
#define assert(c) do { if (!(c)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); exit(1); } } while (0)
static char root[256];
const char *sl_net_card_root(void) { return root; }
static const char *at(const char *p, char *b) { if (!strncmp(p, "/.rockbox", 9)) { snprintf(b, 512, "%s%s", root, p); return b; } return p; }
int sim_open(const char *p, int f, ...) { char b[512]; return open(at(p,b), f, 0666); }
int sim_close(int fd) { return close(fd); }
ssize_t sim_read(int fd, void *b, size_t n) { return read(fd, b, n); }
ssize_t sim_write(int fd, const void *b, size_t n) { return write(fd, b, n); }
off_t sim_lseek(int fd, off_t o, int w) { return lseek(fd, o, w); }
int sim_fsync(int fd) { return fsync(fd); }
int sim_remove(const char *p) { char b[512]; return remove(at(p,b)); }
int sim_rename(const char *a, const char *c) { char b[512], d[512]; return rename(at(a,b), at(c,d)); }
int sim_mkdir(const char *p) { char b[512]; return mkdir(at(p,b), 0777); }
bool sim_file_exists(const char *p) { char b[512]; struct stat st; return !stat(at(p,b), &st); }
bool sim_dir_exists(const char *p) { char b[512]; struct stat st; return !stat(at(p,b), &st) && S_ISDIR(st.st_mode); }
int sim_rmdir(const char *p) { (void)p; return -1; }
DIR *sim_opendir(const char *p) { (void)p; return NULL; }
struct sim_dirent *sim_readdir(DIR *d) { (void)d; return NULL; }
int sim_closedir(DIR *d) { (void)d; return 0; }
struct sl_lib sl_lib;
void sl_log(const char *f, ...) { (void)f; }
bool get_metadata(struct mp3entry *id3, int fd, const char *path) { (void)id3; (void)fd; (void)path; return true; }
bool search_albumart_files(const struct mp3entry *id3, const char *s, char *b, int n) { (void)id3; (void)s; (void)b; (void)n; return false; }
int clip_jpeg_fd(int fd, int t, unsigned long s, struct bitmap *bm, int m, int f, const struct custom_format *c, bool (*x)(int, int)) { (void)fd;(void)t;(void)s;(void)bm;(void)m;(void)f;(void)c;(void)x; return -1; }
int clip_png_fd(int fd, int p, int s, struct bitmap *bm, int m, int f) { (void)fd;(void)p;(void)s;(void)bm;(void)m;(void)f; return -1; }
int read_png_fd(int fd, struct bitmap *bm, int m, int f) { (void)fd;(void)bm;(void)m;(void)f; return -1; }
int read_bmp_fd(int fd, struct bitmap *bm, int m, int f, const struct custom_format *c) { (void)fd;(void)bm;(void)m;(void)f;(void)c; return -1; }
int read_jpeg_fd(int fd, int t, struct bitmap *bm, int m, int f, const struct custom_format *c, bool (*x)(int, int)) { (void)fd;(void)t;(void)bm;(void)m;(void)f;(void)c;(void)x; return -1; }
const size_t JPEG_DECODE_OVERHEAD = 0;
unsigned int create_thread(void (*fn)(void), void *st, size_t sz, unsigned fl, const char *nm IF_PRIO(, int pr) IF_COP(, unsigned int co))
{ (void)fn; (void)st; (void)sz; (void)fl; (void)nm; IF_PRIO((void)pr;) IF_COP((void)co;) return 0; }
void semaphore_init(struct semaphore *s, int m, int st) { (void)s; (void)m; (void)st; }
int semaphore_wait(struct semaphore *s, int t) { (void)s; (void)t; return 0; }
void semaphore_release(struct semaphore *s) { (void)s; }
void yield(void) {}

/* ---- just enough LVGL: boxes, images, delete events and the poll timer */
static char boxes[16], imgs[32];          /* their addresses are the objects */
static int n_imgs;
static struct { lv_obj_t *parent; const lv_image_dsc_t *src; } img_of[32];
static struct { lv_obj_t *o; lv_event_cb_t cb; void *user; } evs[64];
static int n_evs;
static lv_timer_cb_t poll_cb;
static void *cur_user;
static lv_obj_t *cur_obj;
static bool paused;
static bool moving;
static lv_obj_t *hidden;
static uint32_t tick, period;
uint32_t lv_tick_get(void) { return tick; }
void lv_timer_set_period(lv_timer_t *t, uint32_t ms) { (void)t; period = ms; }
static int badge_index = -1, badges;
void lv_timer_pause(lv_timer_t *t) { (void)t; paused = true; }
void lv_timer_resume(lv_timer_t *t) { (void)t; paused = false; }
void lv_timer_ready(lv_timer_t *t) { (void)t; }
bool lv_obj_is_visible(const lv_obj_t *o) { return o != hidden; }
int32_t lv_obj_get_index(const lv_obj_t *o) { (void)o; return 0; }
uint32_t lv_obj_get_child_count(const lv_obj_t *o) { (void)o; return badges + 1; }
void lv_obj_move_to_index(lv_obj_t *o, int32_t i) { (void)o; badge_index = i; }
#define BOX(i) ((lv_obj_t *)&boxes[i])
bool sl_art_page_moving(lv_obj_t *box) { return moving && box == BOX(14); }
lv_obj_t *lv_obj_get_parent(const lv_obj_t *o) { return o == BOX(14) ? BOX(15) : NULL; }
void *lv_event_get_target(lv_event_t *e) { (void)e; return cur_obj; }
void *lv_event_get_user_data(lv_event_t *e) { (void)e; return cur_user; }
void lv_fs_drv_init(lv_fs_drv_t *d) { memset(d, 0, sizeof *d); }
void lv_fs_drv_register(lv_fs_drv_t *d) { (void)d; }
void lv_image_cache_drop(const void *s) { (void)s; }
lv_obj_t *lv_image_create(lv_obj_t *p) { assert(n_imgs < 32); img_of[n_imgs].parent = p; return (lv_obj_t *)&imgs[n_imgs++]; }
void lv_obj_set_size(lv_obj_t *o, int32_t w, int32_t h) { (void)o; assert(w == h && w == SL_ART_GRID); }
void lv_image_set_inner_align(lv_obj_t *o, lv_image_align_t a) { (void)o; assert(a == LV_IMAGE_ALIGN_STRETCH); }
void lv_image_set_src(lv_obj_t *o, const void *s) { img_of[(char *)o - imgs].src = s; }
lv_event_dsc_t *lv_obj_add_event_cb(lv_obj_t *o, lv_event_cb_t c, lv_event_code_t f, void *u)
{ (void)f; assert(n_evs < 64); evs[n_evs].o = o; evs[n_evs].cb = c; evs[n_evs].user = u; n_evs++; return NULL; }
bool lv_obj_remove_event_cb(lv_obj_t *o, lv_event_cb_t c) { return lv_obj_remove_event_cb_with_user_data(o,c,NULL)>0; }
uint32_t lv_obj_remove_event_cb_with_user_data(lv_obj_t *o, lv_event_cb_t c, void *u)
{
    uint32_t n = 0;
    for (int i = 0; i < n_evs; i++)
        if (evs[i].o == o && evs[i].cb == c && evs[i].user == u) { evs[i] = evs[--n_evs]; i--; n++; }
    return n;
}
void lv_obj_add_flag(lv_obj_t *o, lv_obj_flag_t f) { (void)o; (void)f; }
void lv_obj_center(lv_obj_t *o) { (void)o; }
lv_style_value_t lv_obj_get_style_prop(const lv_obj_t *o, lv_part_t p, lv_style_prop_t q) { (void)o;(void)p;(void)q; lv_style_value_t v = {0}; return v; }
void lv_obj_set_style_clip_corner(lv_obj_t *o, bool v, lv_style_selector_t s) { (void)o;(void)v;(void)s; }
void lv_obj_set_style_radius(lv_obj_t *o, int32_t v, lv_style_selector_t s) { (void)o;(void)v;(void)s; }
lv_timer_t *lv_timer_create(lv_timer_cb_t cb, uint32_t period, void *u) { (void)period; (void)u; poll_cb = cb; return (lv_timer_t *)&poll_cb; }
/* LVGL deleting an object: its delete callbacks run, then they are gone */
static void delete_obj(lv_obj_t *o)
{
    for (int i = 0; i < n_evs; i++)
        if (evs[i].o == o) { cur_obj = o; cur_user = evs[i].user; evs[i].cb(NULL); evs[i] = evs[--n_evs]; i--; }
}
static int images_in(lv_obj_t *box) { int n = 0; for (int i = 0; i < n_imgs; i++) n += img_of[i].parent == box; return n; }
static int watching(lv_obj_t *o) { int n = 0; for (int i = 0; i < n_evs; i++) n += evs[i].o == o; return n; }

void lv_obj_delete(lv_obj_t *o)
{
    delete_obj(o);
    img_of[(char *)o-imgs].parent = NULL;
}

/* ---- the card: album 0's 58-pixel thumbnail is a FIFO (a read that waits
 * until the test lets it), album 1's a real file of one colour */
static struct sl_album albums[2];
static int by_title[2];
static char real0[600], real1[600];
static void real_path(int album, char *b)
{
    char p[72]; thumb_path(p, sizeof p, album, SL_ART_ROW); snprintf(b, 600, "%s%s", root, p);
    for (char *s = b + strlen(root) + 1; (s = strchr(s, '/')); s++) { *s = 0; mkdir(b, 0777); *s = '/'; }
}
static void put_thumb(const char *real, int side, uint16_t colour)
{
    lv_image_header_t h; memset(&h, 0, sizeof h);
    h.magic = LV_IMAGE_HEADER_MAGIC; h.cf = LV_COLOR_FORMAT_RGB565; h.w = side; h.h = side; h.stride = side * 2;
    FILE *f = fopen(real, "wb"); assert(f);
    fwrite(&h, sizeof h, 1, f);
    for (int i = 0; i < side * side; i++) fwrite(&colour, 2, 1, f);
    fclose(f);
}
static int jobs_in(int state) { int n = 0; for (int i = 0; i < SC_JOBS; i++) n += __atomic_load_n(&sc_jobs[i].state, __ATOMIC_ACQUIRE) == state; return n; }
/* the poll, once every job a thread has is back */
static void poll_when_done(void)
{
    for (int w = 0; jobs_in(SC_WORKING) && w < 2500; w++) usleep(2000);
    assert(!jobs_in(SC_WORKING));
    assert(poll_cb);
    poll_cb(NULL);
}
static long now_ms(void) { struct timeval t; gettimeofday(&t, NULL); return t.tv_sec * 1000L + t.tv_usec / 1000; }
static void *let_fifo_go(void *arg)
{
    usleep((useconds_t)(intptr_t)arg * 1000);
    /* every reader waiting on it opens and reads nothing (no picture); a
     * reader woken late may miss one writer, so open again until none waits */
    for (int i = 0; i < 1000 && __atomic_load_n(&sc_working, __ATOMIC_ACQUIRE) > 0; i++)
    {
        int fd = open(real0, O_WRONLY | O_NONBLOCK);
        usleep(5000);
        if (fd >= 0) close(fd);
    }
    return NULL;
}

static int arrivals;
static void arrived(lv_obj_t *img) { assert(img == (lv_obj_t *)&imgs[n_imgs - 1]); arrivals++; }

static void page_covers(void)
{
    char path[72], real[600];
    for (int i = 0; i < 2; i++)
    {
        int size = i ? SL_ART_GRID : SL_ART_PAGE;
        thumb_path(path, sizeof path, 1, size);
        snprintf(real, sizeof real, "%s%s", root, path);
        put_thumb(real, size, i ? 0x4567 : 0x1234);
    }
    /* Only the incoming page's visible covers start. They keep loading
     * after the live page moves out of view for the snapshot slide. */
    lv_obj_t *cover = BOX(14), *page = BOX(15);
    hidden = cover;
    assert(sl_art_apply_scaled_async(cover, 1, SL_ART_PAGE));
    assert(!sl_art_preload_page(page, arrived));
    assert(jobs_in(SC_FREE) == SC_JOBS);
    hidden = NULL;
    sl_art_preload_page(BOX(3), arrived);
    assert(jobs_in(SC_FREE) == SC_JOBS);
    assert(!sl_art_preload_page(page, arrived));
    assert(jobs_in(SC_FREE) == SC_JOBS - 1);
    moving = true;
    tick += 1000;   /* a Back gesture held much longer than a normal slide */
    hidden = cover;
    poll_when_done();
    assert(arrivals == 1 && !n_watches && images_in(cover) == 1);
    int tile = n_imgs - 1;

    /* A differently sized copy is already on screen. Borrow it before
     * polling, release the tile, then upgrade without stacking images. */
    hidden = NULL;
    assert(sl_art_apply_scaled_async(cover, 1, SL_ART_GRID));
    assert(sl_art_preload_page(page, arrived));
    assert(n_imgs == tile + 2 && img_of[tile].src == img_of[tile + 1].src);
    lv_obj_delete((lv_obj_t *)&imgs[tile]);
    assert(images_in(cover) == 1 && sc_boxes->temporary && sc_boxes->im->refs == 1);
    assert(*(const uint16_t *)sc_boxes->im->dsc.data == 0x1234);
    hidden = cover;
    sc_reclaim();
    assert(sc_trim && images_in(cover) == 1 && n_watches == 1);
    poll_when_done();
    assert(arrivals == 1 && !n_watches && images_in(cover) == 1);
    assert(!sc_boxes->temporary && *(const uint16_t *)sc_boxes->im->dsc.data == 0x4567);
    lv_obj_delete(sc_boxes->img);
    moving = false;
    hidden = NULL;
    sl_art_trim_previews();
    assert(!sc_boxes && !sc_live && !sc_bytes);
}

int main(int argc, char **argv)
{
    snprintf(root, sizeof root, "%s", argc > 1 ? argv[1] : ".");
    albums[0].title = "Waiting"; albums[0].artist = "Fifo";
    albums[1].title = "Ready"; albums[1].artist = "File";
    sl_lib.albums = albums; sl_lib.n_albums = 2; sl_lib.albums_by_title = by_title;
    real_path(0, real0); real_path(1, real1);
    unlink(real0); assert(!mkfifo(real0, 0666));
    put_thumb(real1, SL_ART_ROW, 0x1234);

    assert(sl_art_apply_scaled_async(BOX(0), 1, SL_ART_ROW));
    assert(sl_art_apply_scaled_async(BOX(1), 1, SL_ART_ROW));
    assert(!images_in(BOX(0)) && watching(BOX(0)) == 1 && poll_cb);
    poll_cb(NULL);
    assert(jobs_in(SC_FREE) == SC_JOBS - 1); /* one shared read */
    badges = 2; /* a badge was added after the request and before the image */
    poll_when_done();
    badges = 0;
    assert(n_imgs == 2 && img_of[0].src == img_of[1].src && badge_index == 1);
    assert(!n_watches && paused && jobs_in(SC_FREE) == SC_JOBS);
    assert(sl_art_apply_scaled_async(BOX(2), 1, SL_ART_ROW));
    assert(n_imgs == 3 && !n_watches && img_of[2].src == img_of[0].src);
    delete_obj((lv_obj_t *)&imgs[0]);
    delete_obj((lv_obj_t *)&imgs[1]);
    const lv_image_dsc_t *d = img_of[2].src;
    assert(d->header.w == SL_ART_ROW && d->data_size == SL_ART_ROW * SL_ART_ROW * 2);
    for (int i=0; i<SL_ART_ROW*SL_ART_ROW; ++i) assert(((const uint16_t *)d->data)[i] == 0x1234);
    delete_obj((lv_obj_t *)&imgs[2]);
    assert(sc_live && !sc_boxes && sc_idle == sc_bytes);
    assert(sl_art_apply_scaled_async(BOX(12), 1, SL_ART_ROW));
    assert(images_in(BOX(12)) == 1 && img_of[n_imgs - 1].src == d && !sc_idle && !n_watches);
    /* The note (child 0) is deleted on a cache hit. After the trim,
     * the cover must go back to 0 below a badge, not its original 1. */
    hidden=BOX(12); badges=1;
    sl_art_trim_previews(); poll_cb(NULL);
    assert(!sc_boxes && !sc_live && !sc_bytes);
    hidden=NULL; badge_index=-1;
    poll_cb(NULL); poll_when_done();
    assert(badge_index==0 && images_in(BOX(12))==1);
    badges=0; delete_obj((lv_obj_t *)&imgs[n_imgs-1]);
    sl_art_trim_previews();
    assert(!sc_live && !sc_bytes);
    printf("PASS: three rows share one read, under badges, until the last is deleted\n");

    /* Recycle the row while its original request is still in flight. */
    assert(sl_art_apply_scaled_async(BOX(3), 1, SL_ART_ROW));
    poll_cb(NULL); delete_obj(BOX(3)); poll_when_done();
    assert(!images_in(BOX(3)) && !n_watches && !sc_live);
    assert(sl_art_apply_scaled_async(BOX(3), 1, SL_ART_ROW));
    delete_obj(BOX(3)); poll_cb(NULL);
    assert(jobs_in(SC_FREE) == SC_JOBS && paused);
    printf("PASS: no late images or work left behind for deleted boxes\n");

    /* Start two sizes of the same source. Both readers stop inside open. */
    for (int i=0; i<SC_JOBS; i++) assert(sl_art_apply_scaled_async(BOX(4+i), 0, SL_ART_ROW-i));
    poll_cb(NULL);
    usleep(50000);
    assert(jobs_in(SC_WORKING) == SC_JOBS && __atomic_load_n(&sc_working,__ATOMIC_ACQUIRE) == SC_JOBS);
    long t0 = now_ms();
    assert(sl_art_apply_scaled_async(BOX(8), 1, SL_ART_ROW));
    for (int k=0; k<100; k++)
    {
        assert(sl_art_apply_scaled_async(BOX(9), 0, SL_ART_ROW));
        delete_obj(BOX(9));
        poll_cb(NULL);
    }
    long took = now_ms()-t0;
    assert(took < 100 && !images_in(BOX(8)) && watching(BOX(8)) == 1);
    printf("PASS: 100 row replacements took %ld ms while all readers were blocked\n",took);
    /* Keep approaching the same row for longer than a single hint. */
    hidden=BOX(8);
    sl_art_next_row(&hidden,1);
    tick+=96;
    poll_cb(NULL);
    sl_art_next_row(&hidden,1);
    tick+=96;
    assert(!images_in(hidden) && jobs_in(SC_WORKING)==SC_JOBS);
    pthread_t th;
    assert(!pthread_create(&th,NULL,let_fifo_go,(void *)(intptr_t)300));
    t0 = now_ms(); sc_settle();
    long waited = now_ms()-t0;
    pthread_join(th,NULL);
    assert(waited >= 250 && waited < 2000 && !__atomic_load_n(&sc_working,__ATOMIC_ACQUIRE));
    poll_when_done(); poll_when_done();
    assert(images_in(BOX(8)) == 1 && !watching(BOX(8)) && period >= 100);
    hidden=NULL;
    delete_obj((lv_obj_t *)&imgs[n_imgs-1]);
    sl_art_trim_previews();
    assert(!sc_live && n_watches == SC_JOBS);
    printf("PASS: USB waited %ld ms. Queued work resumed without a synchronous fallback\n",waited);

    /* No blocking retry on a missing file. Wake the boxes when art arrives. */
    unlink(real0); put_thumb(real0,SL_ART_ROW,0x3210);
    sc_available(0); assert(!paused); poll_cb(NULL); poll_when_done();
    assert(!n_watches && paused);
    for(int i=0; i<SC_JOBS; i++) assert(images_in(BOX(4+i)) == 1);
    for(int i=n_imgs-SC_JOBS; i<n_imgs; i++) delete_obj((lv_obj_t *)&imgs[i]);
    sl_art_trim_previews();
    assert(!sc_live);
    printf("PASS: missing images arrive after generation and rescaling\n");

    /* A transient refusal must not turn into a permanent miss. */
    art_mem_test_kb=5000;
    assert(sl_art_apply_scaled_async(BOX(11),1,SL_ART_ROW));
    poll_cb(NULL); poll_when_done();
    assert(n_watches == 1 && watches[0].retry_at && !images_in(BOX(11)) && !paused && period >= 100);
    art_mem_test_kb=0;
    tick+=SC_RETRY_MS+1; poll_cb(NULL); poll_when_done();
    assert(images_in(BOX(11)) == 1 && !n_watches);
    hidden=BOX(11);
    sl_art_trim_previews(); poll_cb(NULL);
    assert(!sc_boxes && !sc_live && !sc_bytes && watching(BOX(11)) && period >= 100);
    hidden=NULL;
    poll_cb(NULL); poll_when_done();
    assert(images_in(BOX(11)) == 1 && !n_watches);
    delete_obj((lv_obj_t *)&imgs[n_imgs-1]);
    sl_art_trim_previews();
    printf("PASS: a visible row recovers after memory pressure and a hidden row releases its pixels\n");

    unlink(real1);
    assert(sl_art_apply_scaled_async(BOX(13),1,SL_ART_ROW));
    poll_cb(NULL); poll_when_done();
    assert(paused && watching(BOX(13)) && watches[0].preview == SC_MISSING);
    put_thumb(real1, SL_ART_ROW, 0x4567);
    sc_available(1); poll_cb(NULL); poll_when_done();
    assert(images_in(BOX(13))==1);
    delete_obj((lv_obj_t *)&imgs[n_imgs-1]); sl_art_trim_previews();
    printf("PASS: a genuine miss sleeps until a thumbnail appears\n");

    hidden=BOX(14);
    assert(sl_art_apply_scaled_async(hidden,1,SL_ART_ROW));
    poll_cb(NULL);
    assert(!sc_boxes && !images_in(hidden) && jobs_in(SC_FREE)==SC_JOBS);
    sl_art_preload_tile(BOX(15));
    poll_cb(NULL); poll_when_done();
    assert(images_in(hidden)==1);
    hidden=NULL; lv_obj_delete((lv_obj_t *)&imgs[n_imgs-1]); sl_art_trim_previews();
    printf("PASS: the next live tile reads before it turns, other hidden boxes wait\n");

    /* A row approaching the viewport can use a spare reader. Reversing
     * before the next poll cancels it. The visible request wins slot 0. */
    hidden=BOX(6);
    assert(sl_art_apply_scaled_async(hidden,1,SL_ART_ROW));
    sl_art_next_row(&hidden,1);
    sl_art_next_row(NULL,0);
    poll_cb(NULL);
    assert(jobs_in(SC_FREE)==SC_JOBS && !images_in(hidden));
    sl_art_next_row(&hidden,1);
    tick+=150;
    poll_cb(NULL);
    assert(jobs_in(SC_FREE)==SC_JOBS && !images_in(hidden));
    assert(sl_art_apply_scaled_async(BOX(7),0,SL_ART_ROW));
    sl_art_next_row(&hidden,1);
    poll_cb(NULL);
    assert(sc_jobs[0].album==0 && sc_jobs[1].album==1);
    poll_when_done();
    assert(images_in(hidden)==1 && images_in(BOX(7))==1 && !n_watches);
    hidden=NULL;
    for(int i=n_imgs-2;i<n_imgs;i++) delete_obj((lv_obj_t *)&imgs[i]);
    sl_art_trim_previews();
    printf("PASS: album look-ahead expires, reverses and gives visible requests priority\n");

    /* Declining a speculative read should not cost the now-visible
     * cover a full 1.5 s retry. */
    hidden=BOX(3);
    art_mem_test_kb=5000;
    assert(sl_art_apply_scaled_async(hidden,1,SL_ART_ROW));
    sl_art_next_row(&hidden,1);
    poll_cb(NULL); poll_when_done();
    assert(!images_in(hidden) && !sc_trim && sc_ahead_retry && !watches[0].retry_at);
    art_mem_test_kb=0;
    hidden=NULL;
    poll_cb(NULL); poll_when_done();
    assert(images_in(BOX(3))==1 && !n_watches);
    delete_obj((lv_obj_t *)&imgs[n_imgs-1]); sl_art_trim_previews();
    printf("PASS: low memory pauses read-ahead without delaying the visible cover\n");

    page_covers();
    printf("PASS: visible album covers load during slides and reuse the selected thumbnail\n");

    /* A library change can reuse the same album index and box. */
    assert(sl_art_apply_scaled_async(BOX(10),1,SL_ART_ROW));
    poll_cb(NULL);
    sl_art_reset();
    assert(!n_watches && !watching(BOX(10)));
    poll_when_done();
    assert(!sc_live && !images_in(BOX(10)));
    assert(!sl_art_apply_scaled_async(BOX(11),2,SL_ART_ROW));
    assert(!sl_art_apply_scaled_async(BOX(11),1,0));
    assert(!sl_art_apply_scaled_async(BOX(11),-1,SL_ART_ROW));
    assert(jobs_in(SC_FREE)==SC_JOBS && !n_evs);
    printf("PASS: stale results discarded after library reset\n");
    return 0;
}
