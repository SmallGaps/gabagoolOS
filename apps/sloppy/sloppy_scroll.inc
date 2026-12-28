/* The list, before its scrollbar and the objects over it (the index,
 * falling snow, the mini player). For a photo only reuse opaque tiles.
 * Borrow the control centre's spare RGB565 screen until its next capture.
 * The cache does no allocation or file access on a scroll. */
static uint16_t *scroll_pixels(void);
static int az_rows_x2(lv_obj_t *page);

static lv_scroll_cache_t scroll_cache;

/* Only clip the damage from a scroll itself. A change to the floating
 * player or the HUD still invalidates and draws its own pixels. */
static void scroll_clip(lv_obj_t *body, lv_area_t *a)
{
    if (!npages || lv_obj_get_parent(body) != pages[npages - 1]) return;
    if (dev_hud.bar && !lv_obj_has_flag(dev_hud.bar, LV_OBJ_FLAG_HIDDEN) &&
        a->y1 >= SB_H && a->y1 < SB_H + HUD_H && a->y2 >= SB_H + HUD_H)
        a->y1 = SB_H + HUD_H;
    a->x2 = LV_MIN(a->x2, scroll_cache.x2);
    /* On a solid page mini_scrim_cb covers the corners and the gap
     * below the player too. The shadow above it stays in the redraw. */
    lv_area_t core;
    if (mini_core_ok && mini_scrim_page() && mini_core(&core) && a->y1 < core.y1 && mini_on_top(&core))
        a->y2 = LV_MIN(a->y2, core.y1 - 1);
}

static int32_t scroll_rows[H];
static lv_scroll_cache_t scroll_cache = { .rows = scroll_rows, .height = H, .clip_cb = scroll_clip };

/* A slide needs just the page, without the player, clock or HUD. Use
 * the same clean rows as the live viewport. Repaint any missing rows
 * in the snapshot only, leaving the live cache intact. */
static lv_draw_buf_t *scroll_snapshot(lv_obj_t *page)
{
    if (!sl_direct || !disp->scroll_cache || !scroll_cache.obj ||
        lv_obj_get_parent(scroll_cache.obj) != page)
        return lv_snapshot_take(page, LV_COLOR_FORMAT_RGB565);
    lv_draw_buf_t *buf = lv_snapshot_create_draw_buf(page, LV_COLOR_FORMAT_RGB565);
    if (!buf) return NULL;
    scroll_cache.snapshot = buf;
    lv_result_t result = lv_snapshot_take_to_draw_buf(page, LV_COLOR_FORMAT_RGB565, buf);
    scroll_cache.snapshot = NULL;
    if (result == LV_RESULT_OK) return buf;
    lv_draw_buf_destroy(buf);
    return NULL;
}

static void scroll_cache_forget(void)
{
    if (disp) disp->scroll_cache = NULL;
    scroll_cache.obj = NULL;
    scroll_cache.grid = NULL;
    scroll_cache.pixels = NULL;
}

static void scroll_cache_deleted(lv_event_t *e)
{
    if (scroll_cache.obj == lv_event_get_target(e) || scroll_cache.grid == lv_event_get_target(e))
        scroll_cache_forget();
}

static void scroll_cache_start(lv_event_t *e, lv_obj_t *grid)
{
    lv_obj_t *body = lv_event_get_current_target(e);
    if (!npages || lv_obj_get_parent(body) != pages[npages - 1]) return;
    if (lv_event_get_layer(e)->draw_buf != disp->buf_act) return;
    if (!sl_direct || (body == scroll_cache.obj && grid == scroll_cache.grid)) return;
    uint16_t *pixels = scroll_pixels();
    if (!pixels) return;
    memset(scroll_rows, 0xff, sizeof scroll_rows);
    scroll_cache.obj = body;
    scroll_cache.grid = grid;
    scroll_cache.pixels = pixels;
    scroll_cache.x2 = az_rows_x2(lv_obj_get_parent(body));
    disp->scroll_cache = &scroll_cache;
}

static void scroll_cache_begin(lv_event_t *e) { scroll_cache_start(e, NULL); }

static void scroll_cache_attach(lv_obj_t *body)
{
    lv_obj_add_event_cb(body, scroll_cache_begin, LV_EVENT_DRAW_MAIN_BEGIN, NULL);
    lv_obj_add_event_cb(body, scroll_cache_deleted, LV_EVENT_DELETE, NULL);
}
