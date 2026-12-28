/* Thumbnail requests from lists and Home. A scroll can recycle a dozen
 * cells at once. Keep the requests with the boxes that want them, and
 * let at most two native readers touch the card. Rockbox's cover thread
 * shares the UI's OS thread and is for making missing thumbnails at rest.
 * Only the UI accesses LVGL, the library, the watches or the live list. */
enum { SC_FREE, SC_WORKING, SC_MADE, SC_ABSENT, SC_IO, SC_LOW };
#define SC_BUDGET (4u * 1024 * 1024)
#define SC_SPARE (1024u * 1024)
#define SC_RETRY_MS 1500
#define SC_JOBS 2
static struct sc_image {
    lv_image_dsc_t dsc;
    int album, refs;
    unsigned epoch, generation, used;
    struct sc_image *next;
} *sc_live;
/* A picture may be shared by many rows. A binding tracks one LVGL image
 * so the memory watcher can reclaim pictures on covered pages. */
static struct sc_binding {
    struct sc_image *im;
    lv_obj_t *box, *img;
    struct sc_binding *next;
    bool temporary;
} *sc_boxes;
static size_t sc_bytes, sc_idle;
static unsigned sc_clock;
static bool sc_trim;
static uint32_t sc_ahead_retry;
static struct sc_job {
    int state;
    int album, size;
    unsigned epoch, generation;
    bool retry, ahead;
    char real[MAX_PATH + 96];
    struct sc_image *image;
} sc_jobs[SC_JOBS];
static int sc_working;
static lv_timer_t *sc_timer;
#if defined(SIMULATOR) || defined(SLOPPY_NET_TEST)
int sl_art_scaled_jobs_made;
#endif

/* A native worker gets a copy of the complete path. In particular there
 * is no file_exists, open or image decoder lookup on the input thread. */
#pragma push_macro("open")
#pragma push_macro("read")
#pragma push_macro("close")
#undef open
#undef read
#undef close
static struct sc_image *sc_read(const char *path, int size, int *status)
{
    int fd = open(path, O_RDONLY);
    if (fd < 0)
    {
        if (errno == ENOENT) *status = SC_ABSENT;
        return NULL;
    }
    lv_image_header_t h;
    bool ok = read(fd, &h, sizeof h) == (ssize_t)sizeof h &&
              h.magic == LV_IMAGE_HEADER_MAGIC && h.cf == LV_COLOR_FORMAT_RGB565 &&
              h.w && h.w <= SL_ART_GRID && h.h == h.w && h.stride == h.w * 2;
    size_t bytes = (size_t)size * size * 2;
    struct sc_image *im = ok ? malloc(sizeof *im + bytes) : NULL;
    uint16_t *px = im ? (uint16_t *)(im + 1) : NULL;
    size_t src_bytes = ok ? (size_t)h.stride * h.h : 0;
    uint16_t *src = im && h.w != (unsigned)size ? malloc(src_bytes) : px;
    ok = src && read(fd, src, src_bytes) == (ssize_t)src_bytes;
    close(fd);
    if (src != px)
    {
        if (ok) scale565(src, h.w, h.h, px, size, size);
        free(src);
    }
    if (!ok) { free(im); return NULL; }
    memset(im, 0, sizeof *im);
    im->dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
    im->dsc.header.cf = LV_COLOR_FORMAT_RGB565;
    im->dsc.header.w = im->dsc.header.h = size;
    im->dsc.header.stride = size * 2;
    im->dsc.data = (const uint8_t *)px;
    im->dsc.data_size = bytes;
    return im;
}
#pragma pop_macro("open")
#pragma pop_macro("read")
#pragma pop_macro("close")

static void *sc_worker(void *arg)
{
    struct sc_job *j = arg;
#ifdef __linux__
    setpriority(PRIO_PROCESS, (id_t)syscall(SYS_gettid), 10);
#endif
    long kb = art_mem_available_kb();
    /* Reserve a source and destination per reader above the audio floor. */
    long reserve = __atomic_load_n(&sl_art_keep_kb, __ATOMIC_RELAXED) +
                   SC_JOBS * (SL_ART_GRID * SL_ART_GRID + j->size * j->size) * 2 / 1024;
    int status = kb >= 0 && kb < reserve ? SC_LOW : SC_IO;
    j->image = status == SC_LOW ? NULL : sc_read(j->real, j->size, &status);
    /* The file is closed before the UI may reuse the slot or hand off USB. */
    __atomic_sub_fetch(&sc_working, 1, __ATOMIC_ACQ_REL);
    __atomic_store_n(&j->state, j->image ? SC_MADE : status, __ATOMIC_RELEASE);
    return NULL;
}

/* Include reads already in flight in the limit. Idle entries provide
 * a short reverse-scroll cache and are always the first to go. */
static size_t sc_cost(int size)
{
    return sizeof(struct sc_image) + (size_t)size * size * 2;
}
static void sc_evict(size_t need, size_t keep)
{
    while (sc_idle && (sc_bytes + need > SC_BUDGET || sc_idle > keep))
    {
        struct sc_image **old = NULL;
        for (struct sc_image **p = &sc_live; *p; p = &(*p)->next)
            if (!(*p)->refs && (!old || (*p)->used < (*old)->used)) old = p;
        if (!old) break;
        struct sc_image *im = *old;
        *old = im->next;
        sc_idle -= sc_cost(im->dsc.header.w);
        sc_bytes -= sc_cost(im->dsc.header.w);
        lv_image_cache_drop(&im->dsc);
        free(im);
    }
}
static void sc_deleted(lv_event_t *e)
{
    struct sc_binding *b = lv_event_get_user_data(e);
    struct sc_binding **p = &sc_boxes;
    while (*p != b) p = &(*p)->next;
    *p = b->next;
    struct sc_image *im = b->im;
    free(b);
    if (--im->refs) return;
    im->used = ++sc_clock;
    sc_idle += sc_cost(im->dsc.header.w);
    sc_evict(0, SC_SPARE);
}
static struct sc_binding *sc_attach(lv_obj_t *box, int index, struct sc_image *im)
{
    struct sc_binding *b = malloc(sizeof *b);
    if (!b) return NULL;
    lv_obj_t *img = lv_image_create(box);
    if (!img) { free(b); return NULL; }
    *b = (struct sc_binding){ im, box, img, sc_boxes, false };
    sc_boxes = b;
    if (!im->refs++) sc_idle -= sc_cost(im->dsc.header.w);
    lv_obj_add_event_cb(img, sc_deleted, LV_EVENT_DELETE, b);
    lv_image_set_src(img, &im->dsc);
    lv_obj_center(img);
    lv_obj_add_flag(img, LV_OBJ_FLAG_EVENT_BUBBLE);
    lv_obj_set_style_radius(img, lv_obj_get_style_radius(box, 0), 0);
    lv_obj_set_style_clip_corner(img, true, 0);
    /* Badges and selection marks added while we waited stay on top. */
    if (lv_obj_get_child_count(box) > (unsigned)index + 1)
        lv_obj_move_to_index(img, index);
    return b;
}

static bool sc_queue(lv_obj_t *box, int index, int album, int size)
{
    if (n_watches >= (int)(sizeof watches / sizeof watches[0])) return false;
    watches[n_watches++] = (struct watch){ .box=box, .album=album, .size=size, .index=index, .preview=SC_PENDING };
    lv_obj_add_event_cb(box, watch_deleted, LV_EVENT_DELETE, NULL);
    return true;
}
static void sc_reclaim(void)
{
    /* Only run from the UI timer, outside drawing and tree mutation. */
    struct sc_binding *next;
    sc_trim = false;
    for (struct sc_binding *b = sc_boxes; b; b = next)
    {
        next = b->next;
        if (lv_obj_is_visible(b->box)) continue;
        if (b->im->epoch != art_epoch || b->im->generation != thumb_generation) continue;
        if (sl_art_page_moving(b->box)) { sc_trim = true; continue; }
        /* A cache hit can remove the placeholder after we attach. Keep
         * the current stacking position under badges across a trim. */
        if (b->temporary || sc_queue(b->box, lv_obj_get_index(b->img), b->im->album, b->im->dsc.header.w))
            lv_obj_delete(b->img);
    }
    sc_evict(0, 0);
}
void sl_art_trim_previews(void)
{
    sc_evict(0, 0);
    if (sc_boxes && sc_timer)
    {
        sc_trim = true;
        lv_timer_resume(sc_timer);
    }
}
static struct sc_image *sc_find(int album, int size)
{
    for (struct sc_image *im = sc_live; im; im = im->next)
        if (im->epoch == art_epoch && im->generation == thumb_generation &&
            im->album == album && im->dsc.header.w == (unsigned)size) return im;
    return NULL;
}
static void sc_delay(struct watch *w)
{
    w->retry_at = lv_tick_get() + SC_RETRY_MS;
    if (!w->retry_at) w->retry_at = 1;
}

static bool sc_same(const struct sc_job *j, const struct watch *w)
{
    return j->epoch == art_epoch && j->generation == thumb_generation &&
           j->album == w->album && j->size == w->size;
}
static void sc_collect(struct sc_job *j, int status)
{
    struct sc_image *im = j->image;
    size_t cost = sc_cost(j->size);
    if (status == SC_LOW)
    {
        if (j->ahead) sc_ahead_retry = lv_tick_get() + SC_RETRY_MS;
        else sc_trim = true;
    }
    bool wanted = false;
    for (int i = 0; i < n_watches; i++)
        if (watches[i].preview == SC_PENDING && sc_same(j, &watches[i])) { wanted = true; break; }
    if (im && wanted)
    {
        im->album = j->album;
        im->epoch = j->epoch;
        im->generation = j->generation;
        im->used = ++sc_clock;
        im->next = sc_live;
        sc_live = im;
        sc_idle += cost;
    }
    else
    {
        free(im);
        sc_bytes -= cost;
    }
    for (int i = 0; i < n_watches; i++)
    {
        struct watch *w = &watches[i];
        if (w->preview != SC_PENDING || !sc_same(j, w)) continue;
        /* Back off only speculative reads on low memory. Once visible,
         * the box still gets its normal chance to load immediately. */
        if (status == SC_LOW && j->ahead) continue;
        if (status == SC_ABSENT && !j->retry) w->preview = SC_MISSING;
        else if (status != SC_MADE && status != SC_ABSENT) sc_delay(w);
    }
    j->image = NULL;
    __atomic_store_n(&j->state, SC_FREE, __ATOMIC_RELEASE);
}

static bool sc_start(struct sc_job *j, const struct watch *w, bool ahead)
{
    const char *root = sl_net_card_root();
    if (!root || w->album < 0 || w->album >= sl_lib.n_albums) return false;
    int thumb = sizes[0];
    for (unsigned i = 0; i < sizeof sizes / sizeof sizes[0]; i++)
        if (sizes[i] >= w->size && sizes[i] < thumb) thumb = sizes[i];
    char path[72];
    thumb_path(path, sizeof path, w->album, thumb);
    if (snprintf(j->real, sizeof j->real, "%s%s", root, path) >= (int)sizeof j->real) return false;
    j->album = w->album;
    j->size = w->size;
    j->epoch = art_epoch;
    j->generation = thumb_generation;
    j->retry = false;
    j->ahead = ahead;
    pthread_attr_t attr;
    if (pthread_attr_init(&attr)) return false;
    pthread_t th;
    __atomic_store_n(&j->state, SC_WORKING, __ATOMIC_RELEASE);
    __atomic_add_fetch(&sc_working, 1, __ATOMIC_ACQ_REL);
    bool started = !pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED) &&
                   !pthread_attr_setstacksize(&attr, ART_READER_STACK) &&
                   !pthread_create(&th, &attr, sc_worker, j);
    pthread_attr_destroy(&attr);
    if (!started)
    {
        __atomic_sub_fetch(&sc_working, 1, __ATOMIC_ACQ_REL);
        __atomic_store_n(&j->state, SC_FREE, __ATOMIC_RELEASE);
    }
    return started;
}

/* The back of a live tile is clipped until its turn. Give only that
 * face the one-second head start the Home timer sets aside for it. */
void sl_art_preload_tile(lv_obj_t *back)
{
    if (!back || !sc_timer) return;
    for (int i = 0; i < n_watches; i++)
    {
        struct watch *w = &watches[i];
        if (w->preview != SC_PENDING) continue;
        for (lv_obj_t *o = w->box; o; o = lv_obj_get_parent(o))
            if (o == back)
            {
                w->preload_until = lv_tick_get() + 1000;
                lv_timer_set_period(sc_timer, 16);
                lv_timer_resume(sc_timer);
                break;
            }
    }
}

static bool sc_in_flight(const struct watch *w)
{
    for (int i = 0; i < SC_JOBS; i++)
        if (__atomic_load_n(&sc_jobs[i].state, __ATOMIC_ACQUIRE) != SC_FREE &&
            sc_same(&sc_jobs[i], w)) return true;
    return false;
}

/* The same two slots and memory limits apply during a page transition. */
static void sc_dispatch(struct watch *w, bool ahead)
{
    if (sc_in_flight(w)) return;
    int n = 0;
    while (n < SC_JOBS && __atomic_load_n(&sc_jobs[n].state, __ATOMIC_ACQUIRE) != SC_FREE) n++;
    if (n == SC_JOBS) return;
    size_t cost = sc_cost(w->size);
    if (ahead && sc_bytes + cost > SC_BUDGET) return;
    sc_evict(cost, SC_SPARE);
    if (sc_bytes + cost > SC_BUDGET)
    {
        sc_trim = true;
        sc_delay(w);
        return;
    }
    if (!sc_start(&sc_jobs[n], w, ahead))
    {
        sc_delay(w);
        return;
    }
    sc_bytes += cost;
}

static lv_obj_t *sc_temporary(const struct watch *w)
{
    if (w->ready)
        for (struct sc_binding *b = sc_boxes; b; b = b->next)
            if (b->box == w->box && b->temporary) return b->img;
    return NULL;
}

/* A cover tapped in Albums is usually cached at 170 px, while the
 * individual album and artist grids use 219. Share the existing pixels
 * for the first picture without satisfying the pending full-size read. */
static bool sc_borrow(struct watch *w)
{
    struct sc_image *im = sc_find(w->album, SL_ART_GRID);
    if (!im) im = sc_find(w->album, SL_ART_PAGE);
    if (!im) im = sc_find(w->album, SL_ART_SMALL);
    if (!im || sc_temporary(w)) return false;
    struct sc_binding *b = sc_attach(w->box, w->index, im);
    if (!b) return false;
    b->temporary = true;
    lv_obj_set_size(b->img, w->size, w->size);
    lv_image_set_inner_align(b->img, LV_IMAGE_ALIGN_STRETCH);
    return true;
}

bool sl_art_preload_page(lv_obj_t *page, void (*ready)(lv_obj_t *image))
{
    if (!sc_timer) return false;
    bool any = false, borrowed = false;
    for (int i = 0; i < n_watches; i++)
    {
        struct watch *w = &watches[i];
        if (w->preview != SC_PENDING || (w->size != SL_ART_ROW && w->size != SL_ART_SMALL &&
                                         w->size != SL_ART_PAGE && w->size != SL_ART_GRID)) continue;
        lv_obj_t *o = w->box;
        while (o && o != page) o = lv_obj_get_parent(o);
        if (!o || !lv_obj_is_visible(w->box)) continue;
        if (!sc_find(w->album, w->size))
        {
            if (sc_borrow(w)) borrowed = true;
            if (!w->retry_at) sc_dispatch(w, false);
        }
        w->ready = ready;
        any = true;
    }
    if (any)
    {
        lv_timer_set_period(sc_timer, 16);
        lv_timer_resume(sc_timer);
        lv_timer_ready(sc_timer);
    }
    return borrowed;
}

/* Replace the hint on a turn. It lives on pending watches only, so a
 * recycled cell or a library reset cannot leave a stale object pointer. */
void sl_art_next_row(lv_obj_t *const *covers, int count)
{
    if (!sc_timer || !n_watches) return;
    uint32_t until = lv_tick_get() + 120;
    for (int i = 0; i < n_watches; i++)
    {
        struct watch *w = &watches[i];
        w->next_row_until = 0;
        if (w->preview != SC_PENDING) continue;
        for (int k = 0; k < count; k++)
            if (w->box == covers[k]) w->next_row_until = until;
    }
    /* A previously hidden row can now be visible. */
    lv_timer_set_period(sc_timer, 16);
    lv_timer_resume(sc_timer);
}

static void sc_poll(lv_timer_t *t)
{
    (void)t;
    /* Evict before collecting: a freshly read picture is still idle
     * until its waiting boxes take their references below. */
    if (sc_trim) sc_reclaim();
    for (int i = 0; i < SC_JOBS; i++)
    {
        struct sc_job *j = &sc_jobs[i];
        int st = __atomic_load_n(&j->state, __ATOMIC_ACQUIRE);
        if (st != SC_FREE && st != SC_WORKING) sc_collect(j, st);
    }
    uint32_t now = lv_tick_get();
    bool delayed = false, hidden = false, ahead = false;
    if (sc_ahead_retry && (int32_t)(now - sc_ahead_retry) >= 0) sc_ahead_retry = 0;
    /* Any spare slots after visible art and turning tiles can serve
     * the approaching row. Never trim live art to speculate. */
    for (int pass = 0; pass == 0 || (pass == 1 && ahead && !sc_trim && !sc_ahead_retry); pass++)
    for (int i = 0; i < n_watches; i++)
    {
        struct watch *w = &watches[i];
        if (w->preview != SC_PENDING || (pass && !w->next_row_until)) continue;
        if (w->retry_at && (int32_t)(now - w->retry_at) < 0) { delayed = true; continue; }
        w->retry_at = 0;
        bool preload = (w->preload_until && (int32_t)(w->preload_until - now) > 0) ||
                       (w->ready && sl_art_page_moving(w->box));
        if (!preload && !lv_obj_is_visible(w->box))
        {
            hidden = true;
            if (!w->next_row_until || (int32_t)(w->next_row_until - now) <= 0) continue;
            if (!pass) { ahead = true; continue; }
        }
        else if (pass) continue;
        struct sc_image *im = sc_find(w->album, w->size);
        if (im)
        {
            struct sc_binding *b = sc_attach(w->box, w->index, im);
            if (!b) { sc_delay(w); delayed = true; continue; }
            void (*ready)(lv_obj_t *) = w->ready;
            lv_obj_t *old = sc_temporary(w);
            if (old)
            {
                /* The snapshot already shows this cover. The live page
                 * takes over with sharper pixels, without a second fade. */
                lv_obj_delete(old);
                ready = NULL;
            }
            lv_obj_remove_event_cb(w->box, watch_deleted);
            watches[i--] = watches[--n_watches];
#if defined(SIMULATOR) || defined(SLOPPY_NET_TEST)
            sl_art_scaled_jobs_made++;
#endif
            if (ready) ready(b->img);
            continue;
        }
        sc_dispatch(w, pass != 0);
        if (w->retry_at) delayed = true;
    }
    sc_evict(0, SC_SPARE);
    /* If the only queued requests are hidden, recheck at a low rate.
     * Long lists ask for the next visible row on their next scroll. */
    for (int i = 0; i < SC_JOBS; i++)
        if (__atomic_load_n(&sc_jobs[i].state, __ATOMIC_ACQUIRE) != SC_FREE)
        { lv_timer_set_period(sc_timer, 16); return; }
    if (delayed || hidden || sc_trim) lv_timer_set_period(sc_timer, hidden ? 160 : 500);
    else lv_timer_pause(sc_timer);
}

/* A previously absent file has been made or moved from a prior generation.
 * Its read might still be finishing. Retry only once for this notification. */
static void sc_available(int album)
{
    for (int i = 0; i < SC_JOBS; i++)
        if (sc_jobs[i].album == album) sc_jobs[i].retry = true;
    for (int i = 0; i < n_watches; i++)
        if (watches[i].album == album && watches[i].preview != SC_LEGACY)
        {
            watches[i].preview = SC_PENDING;
            watches[i].retry_at = 0;
            lv_timer_set_period(sc_timer, 16);
            lv_timer_resume(sc_timer);
        }
}
bool sl_art_apply_scaled_async(lv_obj_t *box, int album, int size)
{
    if (album < 0 || album >= sl_lib.n_albums || size <= 0 || size > 480) return false;
    int index = (int)lv_obj_get_child_count(box);
    struct sc_image *im = sc_find(album, size);
    if (im && sc_attach(box, index, im)) return true;
    if (!sc_timer) sc_timer = lv_timer_create(sc_poll, 16, NULL);
    if (!sc_timer || !sc_queue(box, index, album, size)) return false;
    lv_timer_set_period(sc_timer, 16);
    lv_timer_resume(sc_timer);
    return true;
}
