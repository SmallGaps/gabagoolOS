/* SLOPPY_SCROLL_TEST=1: real pointer input, rendering and inertia on the
 * R1's direct buffer. The clock and the card are the harness's. */

/* Compare the cached picture with a second paint at the same instant.
 * lv_refr_now would advance animations, including the throw, a second time. */
static void scroll_check_pixels(void)
{
    static uint16_t seen[W * H];
    lv_timer_t *refresh = lv_display_get_refr_timer(disp);
    /* Flush only pending damage. A full redraw here would cover up
     * mistakes at the edges of the HUD and mini player. */
    lv_display_refr_timer(refresh);
    memcpy(seen, pixels, sizeof seen);
    lv_scroll_cache_t *cache = disp->scroll_cache;
    disp->scroll_cache = NULL;
    lv_inv_area(disp, &(lv_area_t){ 0, 0, W - 1, H - 1 });
    lv_display_refr_timer(refresh);
    assert(!disp->scroll_cache);
    disp->scroll_cache = cache;
    assert(!memcmp(seen, pixels, sizeof seen));
}

/* A slow scroll can uncover a single scan line. Make every row of the
 * viewport such a strip, then compare the result to a single live paint. */
static void scroll_check_strips(lv_obj_t *body)
{
    lv_timer_t *refresh = lv_display_get_refr_timer(disp);
    lv_display_refr_timer(refresh);
    scroll_cache_forget();
    lv_area_t box;
    lv_obj_get_coords(body, &box);
    for (int y = box.y1; y <= box.y2; y++)
    {
        lv_inv_area(disp, &(lv_area_t){ 0, y, W - 1, y });
        lv_display_refr_timer(refresh);
    }
    assert(scroll_cache.obj == body);
    scroll_check_pixels();
}

static void scroll_swipes(lv_obj_t *body, bool check)
{
    for (int dir = 0; dir < 2; dir++)
    {
        int start = lv_obj_get_scroll_y(body);
        int y = dir ? 220 : 674;
        t_x = 200;
        t_down = true;
        for (int i = 0; i <= 20; i++)
        {
            int dy = (dir ? 24 : -24) * i;
            t_y = y + dy;
            t_sample(t_x, t_y, true, test_tick + (i ? 16 : 1));
            if (i) pf_frame(16);
            else
            {
                /* A second press arriving just after a poll. */
                lv_timer_reset(lv_indev_get_read_timer(touch));
                touch_wake_event(BUTTON_TOUCHSCREEN, (t_x << 16) | t_y);
                test_tick++;
                lv_timer_handler();
                assert(lv_indev_get_state(touch) == LV_INDEV_STATE_PRESSED);
            }
            /* At 674 the song row extends into the bottom padding. It
             * used to scroll itself into view and lose 242 px of a drag. */
            assert(lv_obj_get_scroll_y(body) == start - dy);
            if (check) scroll_check_pixels();
        }
        t_down = false;
        t_sample(0, 0, false, test_tick + 1);
        touch_wake_event(BUTTON_TOUCHSCREEN | BUTTON_REL, 0);
        test_tick++;
        lv_timer_handler();
        assert(lv_indev_get_state(touch) == LV_INDEV_STATE_RELEASED);
        for (int i = 0; i < 61; i++)
        {
            test_tick += 16;
            lv_timer_handler();
            if (check && lv_indev_get_scroll_obj(touch)) scroll_check_pixels();
        }
    }
    assert(!lv_obj_get_scroll_y(body) && !lv_indev_get_scroll_obj(touch));
}

static void scroll_measure(lv_obj_t *body, const char *name)
{
    for (int i = 0; i < 70; i++) frame(16);
    assert(scroll_cache.obj == body && disp->scroll_cache);
    /* Prime a settled frame after the snow and intro animation. */
    lv_obj_invalidate(lv_screen_active());
    frame(16);
    scroll_swipes(body, true);
    /* Run the same motions with and without the spare buffer. No timing
     * threshold: these are host CPU microseconds, not physical panel FPS. */
    uint16_t *spare = qp_sharp_px;
    for (int use = 0; use < 2; use++)
    {
        scroll_cache_forget();
        qp_sharp_px = use ? spare : NULL;
        lv_obj_invalidate(body);
        frame(50);
        assert(!!disp->scroll_cache == use);
        pf_begin(name);
        for (int r = 0; r < 5; r++) scroll_swipes(body, false);
        double cpu[200];
        assert(pf.n == 200);
        int n = 0;
        for (int i = 0; i < pf.n; i++)
            if (pf.px[i]) cpu[n++] = pf.us[i] - pf.flush_us[i];
        assert(n == 200);
        qsort(cpu, n, sizeof *cpu, pf_cmp);
        printf("scroll %-10s %-6s %d frames, host CPU us p50 %.0f p95 %.0f p99 %.0f max %.0f\n",
               name, use ? "reuse" : "live", n, cpu[n/2], cpu[n*95/100], cpu[n*99/100], cpu[n-1]);
    }
}

static void scroll_painted(lv_event_t *e)
{
    int *paints = lv_event_get_user_data(e);
    (*paints)++;
}

/* Compare a live repaint with a hit on the same visible card. This also
 * catches falling back to the live painter for every frame of a bounce. */
static void scroll_bounce(lv_obj_t *body)
{
    lv_obj_t *card = lv_indev_search_obj(pages[0], &(lv_point_t){200, 300});
    assert(card && card != body);
    int paints = 0;
    lv_obj_add_event_cb(card, scroll_painted, LV_EVENT_DRAW_MAIN, &paints);
    lv_obj_invalidate(body);
    frame(50);
    assert(paints);
    int steps[] = { 12, -12, -24, 24 };
    for (unsigned i = 0; i < ARRAYLEN(steps); i++)
    {
        paints = 0;
        lv_obj_scroll_by(body, 0, steps[i], LV_ANIM_OFF);
        frame(16);
        assert(!paints);
        scroll_check_pixels();
        assert(paints);   /* the live reference drew the card */
    }
    lv_obj_remove_event_cb(card, scroll_painted);
}

static int scroll_ground_px;
static void scroll_ground(lv_event_t *e)
{
    if (disp->scroll_cache) scroll_ground_px += lv_area_get_size(&lv_event_get_layer(e)->_clip_area);
}

/* Nothing is painted beneath the lines that come from the cache, whatever
 * is done to the page around them. */
static void scroll_backgrounds(lv_obj_t *body)
{
    lv_obj_t *page = lv_obj_get_parent(body);
    lv_obj_add_event_cb(page, scroll_ground, LV_EVENT_DRAW_MAIN, NULL);
    lv_obj_scroll_to_y(body, 400, LV_ANIM_OFF);
    frame(16);
    scroll_ground_px = 0;
    lv_obj_scroll_by(body, 0, -12, LV_ANIM_OFF);
    lv_display_refr_timer(lv_display_get_refr_timer(disp));
    assert(scroll_ground_px == 12 * W);
    lv_obj_remove_event_cb(page, scroll_ground);
    for (int i = 0; i < 6; i++)
    {
        switch (i)
        {
        case 0: lv_obj_set_style_bg_opa(page, LV_OPA_50, 0); break;
        case 2: lv_obj_set_style_radius(page, 40, 0); lv_obj_set_style_clip_corner(page, true, 0);
            /* fall through */
        case 1: lv_obj_set_height(page, 500); break;       /* the list goes on past its page */
        case 3: lv_obj_set_x(page, 90); break;
        case 4: lv_obj_set_style_opa_layered(page, LV_OPA_50, 0); break;
        case 5: lv_obj_add_flag(body, LV_OBJ_FLAG_HIDDEN); break;
        }
        for (int k = 0; k < 6; k++)
        {
            lv_obj_scroll_by(body, 0, k & 1 ? 90 : -37, LV_ANIM_OFF);
            lv_inv_area(disp, &(lv_area_t){ 30 * k, 200, 200 + 30 * k, 420 });
            scroll_check_pixels();
        }
        lv_obj_remove_local_style_prop(page, LV_STYLE_BG_OPA, 0);
        lv_obj_remove_local_style_prop(page, LV_STYLE_RADIUS, 0);
        lv_obj_remove_local_style_prop(page, LV_STYLE_CLIP_CORNER, 0);
        lv_obj_remove_local_style_prop(page, LV_STYLE_OPA_LAYERED, 0);
        lv_obj_set_height(page, H);
        lv_obj_set_x(page, 0);
        lv_obj_remove_flag(body, LV_OBJ_FLAG_HIDDEN);
        frame(16);
        scroll_check_pixels();
    }
    lv_obj_scroll_to_y(body, 0, LV_ANIM_OFF);
    frame(16);
}

/* The A-Z rail beside the rows stays as it is while they move. */
static void scroll_rail(lv_obj_t *body)
{
    lv_obj_t *rail = lv_indev_search_obj(lv_screen_active(), &(lv_point_t){AZ_X + AZ_W / 2, 400});
    assert(rail && lv_obj_get_width(rail) == AZ_W && scroll_cache.x2 == AZ_X - 1);
    lv_obj_scroll_by(body, 0, -20, LV_ANIM_OFF);
    for (int i = 0; i < 20; i++) frame(16);       /* a scroll wakes it once */
    int paints = 0;
    lv_obj_add_event_cb(rail, scroll_painted, LV_EVENT_DRAW_MAIN, &paints);
    for (int i = 0; i < 8; i++)
    {
        lv_obj_scroll_by(body, 0, i & 1 ? 11 : -13, LV_ANIM_OFF);   /* still the same letter */
        lv_display_refr_timer(lv_display_get_refr_timer(disp));
        assert(!paints);
        scroll_check_pixels();                    /* this paints all of it */
        lv_inv_area(disp, &(lv_area_t){ AZ_X + 5, 200 + i, W - 1, 400 });
        scroll_check_pixels();                    /* just some of it, no rows */
        paints = 0;
    }
    lv_obj_remove_event_cb(rail, scroll_painted);
    lv_obj_scroll_to_y(body, 0, LV_ANIM_OFF);
    frame(16);
}

/* Reverse a swipe while the top of the list is still springing back.
 * A new drag and the old return animation used to fight for 10 frames. */
static void scroll_catch_bounce(lv_obj_t *body)
{
    touch_at(250, 240, true);
    for (int i = 1; i <= 12; i++) touch_at(250, 240 + i * 24, true);
    touch_at(250, 528, false);
    for (int i = 0; i < 4; i++) frame(16);
    touch_at(250, 620, true);
    int start = lv_obj_get_scroll_y(body);
    assert(start < 0);
    for (int i = 1; i <= 10; i++)
    {
        t_y = 620 - 24 * i;
        test_tick += 16;
        t_trail(250, t_y, true);
        lv_timer_handler();
        assert(lv_obj_get_scroll_y(body) == start + i * 24);
        scroll_check_pixels();
    }
    touch_at(250, 380, false);
    for (int i = 0; i < 60; i++) frame(16);
    lv_obj_scroll_to_y(body, 0, LV_ANIM_OFF);
    frame(16);
}

/* Feed the panel and the UI clock separately. A slow frame can contain
 * an entire flick, or a lift followed immediately by the next swipe. */
static int list_taps, list_holds;
static void list_touch_event(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) list_taps++;
    else list_holds++;
    lv_indev_stop_processing(touch);   /* count the action without leaving this page */
}

static void list_poll(int x, int y, bool down, int ms)
{
    test_tick += ms;
    t_x = x; t_y = y; t_down = down;
    lv_timer_ready(lv_indev_get_read_timer(touch));
    lv_timer_handler();
}

static void list_sample(int y, bool down, int ms)
{
    t_sample(178, y, down, test_tick + ms);
    list_poll(178, y, down, ms);
}

/* A lift read at once, whatever the panel's clock says: the glide has no
 * time to make up, so its speed is still the finger's. */
static void list_lift(int ms)
{
    t_sample(0, 0, false, test_tick + ms);
    list_poll(0, 0, false, 0);
}

static void list_rest(lv_obj_t *body, int y)
{
    /* Even a full-speed chain must come to rest without another touch. */
    for (int i = 0; i < 150 && lv_indev_get_scroll_obj(touch); i++) frame(16);
    assert(!lv_indev_get_scroll_obj(touch));
    lv_obj_scroll_to_y(body, y, LV_ANIM_OFF);
    frame(32);
    assert(lv_obj_get_scroll_y(body) == y);
}

static void list_contacts(lv_obj_t *body)
{
    list_taps = list_holds = 0;
    lv_indev_add_event_cb(touch, list_touch_event, LV_EVENT_CLICKED, NULL);
    lv_indev_add_event_cb(touch, list_touch_event, LV_EVENT_LONG_PRESSED, NULL);

    /* Missing the first or last move of a quick swipe used to open the
     * row at either end. A release with coordinates (0,0) is common. */
    for (int kind = 0; kind < 5; kind++)
    {
        list_rest(body, 0);
        if (kind == 3)
        {
            last_touch_ms = sl_ms() - 2000;
            assert(touch_idle(sl_ms()));
        }
        t_sample(178, 564, true, test_tick + 10);
        if (kind == 0) list_poll(178, 564, true, 10);
        t_sample(178, 516, true, test_tick + 24);
        t_sample(178, 474, true, test_tick + 36);
        if (kind == 1) list_poll(178, 474, true, 36);
        t_sample(0, 0, false, test_tick + 42);
        if (kind == 3) touch_wake_event(BUTTON_TOUCHSCREEN, (178 << 16) | 564);
        if (kind == 4)
        {
            last_touch_ms = sl_ms() - 2000;
            assert(!touch_idle(sl_ms()));     /* pending contact while going idle */
        }
        list_poll(0, 0, false, 56);
        /* A list already under the finger also makes up the wait. */
        int y = lv_obj_get_scroll_y(body);
        assert(kind < 2 ? y > 90 && y < 90 + 160 : y == 90);
        assert(lv_indev_get_scroll_obj(touch) == body);
        assert(lv_indev_get_state(touch) == LV_INDEV_STATE_RELEASED);
        frame(16);
        assert(lv_obj_get_scroll_y(body) > y && !list_taps);
    }

    /* A tap or hold on a moving row stops it. The next settled tap
     * should work immediately, with no time-based lockout. */
    list_sample(433, true, 8);
    list_sample(433, true, 23);
    int stopped = lv_obj_get_scroll_y(body);
    assert(!lv_indev_get_scroll_obj(touch));
    frame(480);
    list_sample(434, false, 8);
    assert(!list_taps && !list_holds && lv_obj_get_scroll_y(body) == stopped);
    list_sample(433, true, 8);
    list_sample(435, true, 16);
    list_sample(435, false, 20);
    assert(list_taps == 1 && !list_holds);

    /* Crossing the threshold and coming back between polls is still
     * movement. Holding after a drag, on the other hand, kills inertia. */
    list_rest(body, 0);
    list_sample(560, true, 16);
    t_sample(178, 492, true, test_tick + 10);
    t_sample(178, 562, true, test_tick + 36);
    list_sample(562, false, 42);
    assert(list_taps == 1 && !lv_indev_get_scroll_obj(touch));
    list_sample(560, true, 16);
    list_sample(556, true, 16);
    list_sample(552, true, 16);
    assert(lv_obj_get_scroll_y(body) == 0);
    list_sample(467, true, 32);
    list_sample(467, false, 130);
    frame(64);
    assert(!lv_indev_get_scroll_obj(touch) && lv_obj_get_scroll_y(body) == 93);

    /* Re-touch with no empty poll. Never join the end of a flick to
     * the next finger-down as a large reverse movement. */
    list_sample(515, true, 16);
    list_sample(462, true, 24);
    t_sample(0, 0, false, test_tick + 5);
    t_sample(178, 570, true, test_tick + 15);
    list_poll(178, 570, true, 16);
    list_sample(498, true, 24);
    list_sample(444, true, 16);
    list_sample(444, false, 10);
    assert(lv_obj_get_scroll_y(body) >= 93 + 53 + 126);
    assert(list_taps == 1 && !list_holds && g_state == G_IDLE);

    /* A top-layer button owns the touch even over a coasting list. */
    lv_obj_t *popup = box(lv_layer_top());
    lv_obj_set_size(popup, 240, 160);
    lv_obj_set_pos(popup, 80, 340);
    lv_obj_add_flag(popup, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_update_layout(popup);
    assert(lv_indev_get_scroll_obj(touch) == body);
    list_sample(433, true, 12);
    list_sample(433, false, 24);
    assert(list_taps == 2);
    /* A complete swipe on that button must not replay the queued wake
     * press as a tap, even though it isn't part of a list. */
    last_touch_ms = sl_ms() - 2000;
    assert(touch_idle(sl_ms()));
    t_sample(178, 433, true, test_tick + 3);
    t_sample(178, 381, true, test_tick + 25);
    t_sample(0, 0, false, test_tick + 30);
    touch_wake_event(BUTTON_TOUCHSCREEN, (178 << 16) | 433);
    list_poll(0, 0, false, 40);
    frame(32);
    assert(list_taps == 2 && g_state == G_IDLE);
    lv_obj_delete(popup);

    /* Using a hardware key can end contact without a recorded lift. */
    list_rest(body, 0);
    list_sample(530, true, 16);
    list_poll(0, 0, false, 24);
    assert(list_taps == 2);
    t_sample(178, 530, true, test_tick + 4);
    t_sample(178, 400, true, test_tick + 48);
    list_sample(400, false, 60);
    assert(list_taps == 2 && lv_obj_get_scroll_y(body) == 130);
    assert(lv_indev_get_scroll_obj(touch) == body);
    lv_indev_remove_event_cb_with_user_data(touch, list_touch_event, NULL);
    list_rest(body, 0);
}

/* Same 256 px in 128 ms, both ways, starting at different places. The
 * row first pressed will be recycled mid-glide on the virtual lists. */
static void list_glides(lv_obj_t *body, const char *name)
{
    int min_px = INT_MAX, max_px = 0;
    for (int sign = -1; sign <= 1; sign += 2)
    for (int start = 425; start <= 665; start += 80)
    for (int dt = 8; dt <= 64; dt *= 2)
    {
        int y = sign < 0 ? start : H - start;
        list_rest(body, 4096);
        list_sample(y, true, 16);
        for (int t = dt; t <= 128; t += dt) list_sample(y + sign * 2 * t, true, dt);
        list_lift(6);
        assert(lv_obj_get_scroll_y(body) == 4096 - sign * 256);
        int glide_ms = 0, tick = dt == 8 ? 16 : dt;
        while (lv_indev_get_scroll_obj(touch) && glide_ms < 1600)
        {
            int p = lv_obj_get_scroll_y(body);
            test_tick += tick; lv_timer_handler();
            assert((p - lv_obj_get_scroll_y(body)) * sign >= 0);
            glide_ms += tick;
        }
        int distance = (4096 - lv_obj_get_scroll_y(body)) * sign;
        assert(glide_ms > 600 && glide_ms < 1300 && distance > 700 && distance < 1000);
        min_px = LV_MIN(min_px, distance);
        max_px = LV_MAX(max_px, distance);
    }
    printf("flick %s: 32 replays, 256 px in 128 ms, travel %d to %d px\n", name, min_px, max_px);
    assert(max_px - min_px <= 6);
    list_rest(body, 0);

    /* Lift on a reversal and wait before lifting. The former takes the
     * new direction, the latter should not create a second motion. */
    list_rest(body, 4096);
    list_sample(540, true, 16);
    list_sample(420, true, 32);
    list_sample(310, true, 32);
    list_sample(345, true, 16);
    list_sample(380, true, 16);
    list_sample(380, false, 6);
    int turn = lv_obj_get_scroll_y(body);
    frame(32);
    assert(lv_obj_get_scroll_y(body) < turn);
    list_rest(body, 4096);
    sl_flip_apply(true);
    list_sample(340, true, 16);
    list_sample(210, true, 64);
    list_lift(10);
    assert(lv_obj_get_scroll_y(body) == 4096 - 130);
    frame(16);
    assert(lv_obj_get_scroll_y(body) < 4096 - 130);
    sl_flip_apply(false);
    list_rest(body, 0);
}

/* Two flicks with a short gap, a precision adjustment and a reversal.
 * The list must still follow each finger exactly until lift. */
static int list_flick(lv_obj_t *body, int sign, int step, int tail, int hold)
{
    int y = sign > 0 ? 600 : 200;
    bool catching = lv_indev_get_scroll_velocity_y(touch) != 0;
    list_sample(y, true, 16);
    /* A fast list can still coast on the first, directionless report. */
    int base = lv_obj_get_scroll_y(body);
    for (int i = 1; i <= 6; i++)
    {
        y -= sign * step;
        list_sample(y, true, 16);
        int distance = step * i;
        assert(lv_obj_get_scroll_y(body) == base + (distance < (catching ? 5 : 10) ? 0 : sign * distance));
    }
    if (tail) list_sample(y + sign * tail, true, 12);
    list_lift(hold);
    return -lv_indev_get_scroll_velocity_y(touch);
}

/* One down position is all the R1 sometimes gives us. A brief
 * brush must coast exactly like no contact, even when the lift was
 * already in the queue. A real tap, hold or reverse drag takes over. */
static void list_brush(lv_obj_t *body, int sign, int step)
{
    int ref_y = 0, ref_v = 0;
    for (int kind = 0; kind < 9; kind++)
    {
        list_rest(body, 4096);
        int glide = kind == 5 ? 10 : step;
        assert(list_flick(body, sign, glide, 0, 8) == sign * (glide * 125 / 2));
        frame(48);
        if (kind == 0) frame(16);
        else if (kind == 2) { frame(16); t_sample(178, 412, true, test_tick); }
        else list_sample(412, true, 16);
        if (kind == 5) assert(!lv_indev_get_scroll_obj(touch));  /* slow: stop at once */
        if (kind == 0) frame(23);
        else if (kind == 3) list_sample(412, true, 23);
        else if (kind == 4) list_sample(412 + sign * 46, true, 23);
        else if (kind == 6) list_poll(178, 412, true, 48); /* no more reports */
        else if (kind == 7)
        {
            /* A hardware key cancelled the contact with no lift. */
            list_poll(0, 0, false, 23);
            assert(!finger.down && !finger.awaiting_motion && !finger.list);
        }
        else if (kind == 8)
        {
            /* Diagonal jitter crosses slop but claims neither axis. */
            t_sample(169, 421, true, test_tick + 20);
            list_sample(0, false, 23);
        }
        else list_sample(0, false, 23);
        if (kind == 0)
        {
            ref_y = lv_obj_get_scroll_y(body);
            ref_v = lv_indev_get_scroll_velocity_y(touch);
            assert(ref_v * sign < -TOUCH_BRUSH);
        }
        else if (kind <= 2 || kind == 7)
        {
            assert(lv_obj_get_scroll_y(body) == ref_y && lv_indev_get_scroll_velocity_y(touch) == ref_v);
            assert(g_state == G_IDLE && !finger.down && !finger.awaiting_motion);
        }
        else if (kind == 4)
        {
            list_lift(12);
            assert(lv_indev_get_scroll_velocity_y(touch) == sign * 2000);
        }
        else
        {
            assert(!lv_indev_get_scroll_obj(touch));
            if (kind == 3 || kind == 6) list_sample(0, false, 23);
        }
        assert(!list_taps);
    }
}

static void list_continuation(lv_obj_t *body)
{
    list_taps = 0;
    lv_indev_add_event_cb(touch, list_touch_event, LV_EVENT_CLICKED, NULL);
    for (int sign = -1; sign <= 1; sign += 2)
    {
        list_brush(body, sign, 64);
        list_brush(body, sign, 24);
        list_rest(body, 40000);
        assert(list_flick(body, sign, 56, 0, 8) == sign * 3500);
        frame(48);
        int prior = abs(lv_indev_get_scroll_velocity_y(touch));
        assert(prior > 2500);
        int next = sign * list_flick(body, sign, 32, 6, 8);
        assert(next > prior);
        for (int j = 0; j < 8; j++)
        {
            frame(64);
            int v = sign * list_flick(body, sign, 79, 0, 8);
            assert(v > next && v < LV_INDEV_MAX_VELOCITY_Y);
            next = v;
        }
        assert(next > 10000);
        /* A deliberate short nudge can still slow down a racing list.
         * Don't force it back up to the previous velocity. */
        frame(48);
        int fast = abs(lv_indev_get_scroll_velocity_y(touch));
        int gentle = sign * list_flick(body, sign, 19, 0, 8);
        assert(gentle > 0 && gentle < fast / 2);
        frame(48);
        assert(list_flick(body, -sign, 32, 0, 8) == -sign * 2000);
        frame(48);
        assert(list_flick(body, -sign, 6, 0, 8) == -sign * 375);
        frame(16);
        assert(list_flick(body, -sign, 48, 0, 90) == 0);
        for (int hook = 0; hook <= 18; hook += 3)
        {
            list_rest(body, 4096);
            assert(list_flick(body, sign, 32, hook, 8) == sign * 2000);
        }
        list_rest(body, 4096);
        assert(list_flick(body, sign, 32, 40, 8) * sign < 0);

        /* A wobble of five pixels at touch-down can't reverse the
         * short stroke that actually crossed the scroll threshold. */
        list_rest(body, 4096);
        list_sample(400, true, 16);
        list_sample(400 + sign * 5, true, 8);
        for (int i = 1; i <= 3; i++) list_sample(400 + sign * (5 - 6 * i), true, 8);
        list_lift(4);
        assert(lv_obj_get_scroll_y(body) == 4096 + sign * 13);
        assert(lv_indev_get_scroll_velocity_y(touch) == -sign * 750);

        /* Out and back, ending near the origin. A small hook after
         * the return shouldn't undo the deliberate reversal. */
        list_rest(body, 4096);
        for (int i = 0; i <= 6; i++) list_sample(400 - sign * 32 * (3 - abs(3 - i)), true, 16);
        list_sample(400 - sign * 8, true, 12);
        list_lift(4);
        assert(lv_indev_get_scroll_velocity_y(touch) == sign * 2000);

        /* A nine-pixel return sustained over 42 ms means the finger
         * settled, not a continuation of the previous rapid movement. */
        list_rest(body, 4096);
        for (int i = 0; i <= 3; i++) list_sample(400 - sign * 32 * i, true, 16);
        for (int i = 1; i <= 3; i++) list_sample(400 - sign * (96 - i * 3), true, 14);
        list_sample(0, false, 4);
        assert(!lv_indev_get_scroll_velocity_y(touch));
    }
    assert(!list_taps);
    lv_indev_remove_event_cb_with_user_data(touch, list_touch_event, NULL);
    list_rest(body, 0);
}

static int list_shown;
static void list_presented(lv_event_t *e)
{
    list_shown = lv_obj_get_scroll_y(lv_event_get_user_data(e));
}

/* The picture that follows the lift moves on, by the time the list has
 * stood still and no more. It used to repeat the last one. */
static void list_lift_picture(lv_obj_t *body)
{
    lv_display_add_event_cb(disp, list_presented, LV_EVENT_REFR_READY, body);
    for (int late = 0; late < 2; late++)
    {
        list_rest(body, 4096);
        list_sample(600, true, 16);
        for (int i = 1; i <= 6; i++) list_sample(600 - 32 * i, true, 16);
        assert(list_shown == 4096 + 192);
        /* The finger's last 16 px can arrive with its lift. */
        if (late) t_sample(178, 392, true, test_tick + 8);
        list_sample(0, false, 16);
        int step = list_shown - 4096 - 192;
        assert(step >= 28 && step <= 32);
    }
    /* That first step can already be the last, at the end of the list.
     * Leave no throw running for the next contact to trip over. */
    list_rest(body, 200);
    list_sample(300, true, 16);
    for (int i = 1; i <= 6; i++) list_sample(300 + 32 * i, true, 16);
    assert(lv_obj_get_scroll_y(body) == 8);
    list_sample(0, false, 16);
    assert(lv_obj_get_scroll_y(body) < 0 && lv_obj_get_scroll_y(body) > -32);
    assert(!lv_indev_get_scroll_obj(touch) && !lv_anim_get(touch, NULL));
    for (int i = 0; i < 40; i++) frame(16);
    assert(lv_obj_get_scroll_y(body) == 0);
    lv_display_remove_event_cb_with_user_data(disp, list_presented, body);
    list_rest(body, 0);
}
/* Sampled at the measured R1 cadence. The screen must keep moving
 * between reports, but a stop must return to the exact raw position. */
static void follow_inputs(lv_obj_t *body)
{
    for (int flip = 0; flip <= 1; flip++)
    {
        sl_flip_apply(flip);
        for (int clock = 0; clock < 2; clock++)
        {
            list_rest(body, 4096);
            uint32_t origin = test_tick;
            int next = 0, raw = 0, previous = 0;
            for (int t = 0; t <= 384; t += 16)
            {
                while (next <= 276 && next <= t)
                {
                    raw = 640 - next * 600 / 1000;
                    if (flip) raw = H - 1 - raw;
                    t_sample(178, raw, true, origin + next + clock * 5000000u);
                    next += 23;
                }
                list_poll(178, raw, true, t ? 16 : 0);
                int y = lv_obj_get_scroll_y(body) - 4096;
                int measured = 640 - (flip ? H - 1 - raw : raw);
                assert(y >= measured && y <= measured + TOUCH_LEAD_PX);
                if (clock || t >= 336) assert(y == measured);
                if (!clock && t >= 96 && t <= 272) assert(y > previous);
                previous = y;
            }
            list_sample(0, false, 8);
            assert(!lv_indev_get_scroll_obj(touch) && lv_obj_get_scroll_y(body) == 4096 + 165);
        }
        /* A flick is followed all the way between reports. Held to a few
         * pixels it nearly stopped in every gap, then leapt to catch up. */
        for (int phase = 0; phase < 23; phase += 3)
        {
            list_rest(body, 4096);
            uint32_t origin = test_tick - phase;
            int next = 0, raw = 0, last = 0;
            for (int t = 0; t <= 112; t += 16)
            {
                for (; next <= t + phase; next += 23)
                {
                    raw = flip ? H - 1 - 640 + next * 4 : 640 - next * 4;
                    t_sample(178, raw, true, origin + next);
                }
                list_poll(178, raw, true, t ? 16 : 0);
                int y = lv_obj_get_scroll_y(body) - 4096;
                if (t >= 80) assert(y - last >= 60 && y - last <= 68);
                last = y;
            }
            /* It stops dead: back under the finger, and no glide. */
            list_poll(178, raw, true, 80);
            assert(lv_obj_get_scroll_y(body) == 4096 + 640 - (flip ? H - 1 - raw : raw));
            list_sample(0, false, 16);
            assert(!lv_indev_get_scroll_obj(touch));
        }
        /* A repeated poll must not drop the lead and reverse the list
         * as the finger approaches either end. Stop 5 px short. */
        for (int sign = -1; sign <= 1; sign += 2)
        {
            for (int phase = 0; phase < 12; phase++)
            {
                int end = lv_obj_get_scroll_y(body) + lv_obj_get_scroll_bottom(body);
                int base = sign > 0 ? 145 : end - 145, last = 0, next = 0, raw = 400;
                list_rest(body, base);
                uint32_t origin = test_tick;
                for (int t = 0; t <= 240; t += 16)
                {
                    while (next <= 230 && next + phase <= t)
                    {
                        raw = 400 + sign * (next / 23) * 14;
                        if (flip) raw = H - 1 - raw;
                        t_sample(178, raw, true, origin + next);
                        next += 23;
                    }
                    if (next) list_poll(178, raw, true, t ? 16 : 0);
                    int travel = sign * (base - lv_obj_get_scroll_y(body));
                    assert(travel >= last && travel <= 145);
                    last = travel;
                }
                if (next == 230)
                {
                    raw = 400 + sign * 140;
                    if (flip) raw = H - 1 - raw;
                    t_sample(178, raw, true, origin + 230);
                }
                list_poll(178, raw, true, 80);
                assert(lv_obj_get_scroll_y(body) == base - sign * 140);
                list_sample(0, false, 20);
                assert(!lv_indev_get_scroll_obj(touch));
            }
        }
        /* A delayed next report must not pull a moving list back while
         * it is in transit. No new report eventually restores raw y. */
        list_rest(body, 4096);
        for (int i = 0; i <= 4; i++) list_sample(flip ? H - 1 - 580 + i * 14 : 580 - i * 14, true, 23);
        int still = flip ? H - 1 - 524 : 524;
        list_poll(178, still, true, 29);
        int predicted = lv_obj_get_scroll_y(body);
        assert(predicted > 4096 + 56);
        list_poll(178, still, true, 16);
        assert(lv_obj_get_scroll_y(body) == predicted);
        list_poll(178, still, true, 16);
        assert(lv_obj_get_scroll_y(body) == 4096 + 56);
        list_sample(0, false, 32);
        /* A turn queued with the lift must supersede the earlier lead. */
        list_rest(body, 4096);
        for (int i = 0; i < 6; i++) list_sample(flip ? H - 1 - 650 + 44 * i : 650 - 44 * i, true, 22);
        int raw = flip ? H - 1 - 430 : 430;
        list_poll(178, raw, true, 16);
        list_poll(178, raw, true, 16);
        assert(lv_obj_get_scroll_y(body) > 4096 + 220);
        t_sample(178, raw + (flip ? -44 : 44), true, test_tick - 10);
        list_sample(0, false, 16);
        assert(lv_obj_get_scroll_y(body) == 4096 + 176 && lv_indev_get_scroll_velocity_y(touch) > 0);
    }
    sl_flip_apply(false);
    list_rest(body, 4096);
    /* Starting from the newest point would reduce this to an 8 px tap. */
    list_taps = 0;
    lv_indev_add_event_cb(touch, list_touch_event, LV_EVENT_CLICKED, NULL);
    t_sample(178, 520, true, test_tick + 1);
    t_sample(178, 515, true, test_tick + 24);
    list_poll(178, 515, true, 24);
    t_sample(178, 507, true, test_tick + 23);
    list_sample(0, false, 45);
    assert(!list_taps && lv_obj_get_scroll_y(body) >= 4096 + 13 && lv_indev_get_scroll_velocity_y(touch) < 0);
    lv_indev_remove_event_cb_with_user_data(touch, list_touch_event, NULL);
    list_rest(body, 0);
}

static void list_latency(lv_obj_t *body)
{
    list_rest(body, 0);
    list_shown = 0;
    lv_display_add_event_cb(disp, list_presented, LV_EVENT_REFR_READY, body);
    list_sample(600, true, 16);
    /* The UI returns to the loop with a move already queued. Neither
     * the next 16 ms input tick nor a repeat button event is due. */
    test_tick += 4;
    t_sample(178, 548, true, test_tick);
    t_y = 548;
    touch_motion_ready();
    lv_timer_handler();
    assert(list_shown == 52);
    lv_display_remove_event_cb_with_user_data(disp, list_presented, body);
    list_sample(0, false, 90);
    list_rest(body, 0);

    /* A list in the top layer still uses LVGL's pixels-per-read throw.
     * Leave its normal polling rate alone. */
    lv_obj_t *panel = lv_obj_create(lv_layer_top());
    lv_obj_set_pos(panel, 20, 100);
    lv_obj_set_size(panel, 340, 540);
    lv_obj_set_scroll_dir(panel, LV_DIR_VER);
    lv_obj_t *spacer = box(panel);
    lv_obj_set_size(spacer, 10, 1800);
    frame(48);
    list_sample(550, true, 16);
    list_sample(510, true, 16);
    assert(lv_indev_get_scroll_obj(touch) == panel && !finger.list);
    int held = lv_obj_get_scroll_y(panel);
    test_tick += 4;
    t_sample(178, 470, true, test_tick);
    t_y = 470;
    touch_motion_ready();
    lv_timer_handler();
    assert(lv_obj_get_scroll_y(panel) == held);
    frame(12);
    assert(lv_obj_get_scroll_y(panel) == held + 40);
    list_sample(0, false, 90);
    lv_obj_delete(panel);
    frame(80);
}

static void slide_input(int x, bool down)
{
    t_sample(x, 380, down, test_tick + 16);
    list_poll(x, 380, down, 16);
}

/* Compare the entire split screen, including both sides of an odd seam.
 * The status bar, mini player and performance display are separate. */
static void slide_pixels(void)
{
    lv_draw_buf_t *b = lv_snapshot_take(ps.surface, LV_COLOR_FORMAT_RGB565);
    assert(b && b->header.stride == W * 2);
    for (int y = 0; y < H; y++)
    {
        const uint16_t *out = (uint16_t *)b->data + y * W;
        const uint16_t *under = (uint16_t *)ps.buf[0]->data + y * W;
        const uint16_t *over = (uint16_t *)ps.buf[1]->data + y * W;
        assert(!memcmp(out, under + W * 3 / 10 - ps.x * 3 / 10, ps.x * 2));
        assert(!memcmp(out + ps.x, over, (W - ps.x) * 2));
    }
    lv_draw_buf_destroy(b);
}

/* Snapshots can read the scroll cache, but must agree with a fresh
 * capture, including recently invalidated labels and arriving artwork. */
static void slide_snapshot(lv_obj_t *p)
{
    lv_draw_buf_t *a = scroll_snapshot(p);
    lv_draw_buf_t *b = lv_snapshot_take(p, LV_COLOR_FORMAT_RGB565);
    assert(a && b && a->header.stride == W * 2 && b->header.stride == W * 2);
    assert(!memcmp(a->data, b->data, W * H * 2));
    lv_draw_buf_destroy(a);
    lv_draw_buf_destroy(b);
}

static void count_refresh_request(lv_event_t *e)
{
    int *requests = lv_event_get_user_data(e);
    (*requests)++;
}

/* Repeated style changes within one suspended batch should wake a
 * sleeping refresh timer once. Sizes must still reflect the final text. */
static void page_layout_checks(void)
{
    lv_obj_t *page = box(lv_screen_active());
    lv_obj_t *a = text(page, "A", &ss_regular_18, C_TEXT);
    lv_obj_t *b = text(page, "B", &ss_regular_18, C_TEXT);
    lv_label_set_long_mode(b, LV_LABEL_LONG_CLIP);
    lv_obj_update_layout(page);
    int w = lv_obj_get_width(a), requests = 0;
    lv_timer_t *refresh = lv_display_get_refr_timer(disp);
    lv_display_add_event_cb(disp, count_refresh_request, LV_EVENT_REFR_REQUEST, &requests);
    lv_display_enable_invalidation(disp, false);
    lv_timer_pause(refresh);
    lv_label_set_text(a, "New title");
    lv_label_set_text(b, "New title");
    assert(requests == 1 && !lv_timer_get_paused(refresh));
    lv_timer_pause(refresh);
    lv_obj_mark_layout_as_dirty(b);
    assert(requests == 2 && !lv_timer_get_paused(refresh));
    lv_obj_update_layout(page);
    assert(lv_obj_get_width(a) > w && lv_obj_get_width(a) == lv_obj_get_width(b));
    int line = lv_obj_get_height(a);
    lv_obj_set_width(a, lv_obj_get_width(b) + 4);
    lv_label_set_text(a, "New title new title new title");
    lv_obj_update_layout(page);
    assert(lv_obj_get_height(a) >= 2 * line);
    lv_label_set_text(a, "A");
    lv_obj_update_layout(page);
    assert(lv_obj_get_height(a) == line);
    lv_display_enable_invalidation(disp, true);
    lv_display_remove_event_cb_with_user_data(disp, count_refresh_request, &requests);
    lv_obj_delete(page);
    frame(16);
}

/* Vary how long the screen takes to present the first step. The
 * second step must be one frame later on the curve in either case. */
static void slide_first_flip(void)
{
    for (int delay = 6; delay <= 30; delay += 12)
    {
        lv_obj_t *p;
        page_new("Timing", &p);
        page_push(p);
        for (int back = 0; back <= 1; back++)
        {
            if (back) page_pop();
            lv_display_refr_timer(lv_display_get_refr_timer(disp));
            assert(ps.page == p && ps.drawn);
            int first = ps.x;
            test_tick += delay;
            lv_anim_refr_now();
            int step = back ? ps.x - first : first - ps.x;
            assert(step >= 45 && step <= 64);
            frame(400);
            assert(!ps.page);
        }
    }
}

static void slide_checks(void)
{
    int depth = npages;
    songs_page();
    lv_obj_t *songs = pages[depth];
    /* No clock advance: the very first refresh should show movement.
     * Bound that step just like the subsequent ones. */
    assert(ps.page == songs && ps.x < W && W - ps.x <= 64);
    int x = ps.x, steps = 1;
    lv_timer_handler();
    assert(ps.drawn && ps.x == x);
    slide_pixels();
    for (int i = 0; i < 20; i++)
    {
        frame(16);
        int now = ps.page ? ps.x : 0;
        assert(now <= x && x - now <= 64);
        steps += x != now;
        x = now;
    }
    assert(steps >= 12 && !ps.page);
    list_rest(top_body(), 3800);
    frame(300);
    slide_snapshot(songs);
    struct song_list_view *v = pm_songs(songs);
    assert(v && v->indexes[6] >= 0);
    lv_label_set_text(v->parts[6].title, "Only this line changed");
    slide_snapshot(songs);
    frame(500);

    lv_obj_t *p;
    page_new("Second", &p);
    page_push(p);
    frame(400);
    assert(ps_saved_page == songs && disp->snapshot_owner == songs);
    lv_draw_buf_t *saved = ps_saved;
    slide_input(12, true);
    slide_input(75, true);
    assert(g_state == G_BACK && ps.dragging && ps.x == 63 && ps.buf[0] == saved);
    lv_draw_buf_t *over = ps.buf[1];
    slide_pixels();
    slide_input(198, true);
    assert(ps.x == 186);
    slide_pixels();
    slide_input(34, true);
    int released = ps.x;
    slide_input(34, false);
    assert(ps.x == released);
    assert(!ps.dragging && !ps_back && ps.buf[0] == saved && ps.buf[1] == over);
    frame(350);
    assert(npages == depth + 2 && !ps.page && lv_obj_get_x(p) == 0);

    /* A timer can invalidate the return picture during the spring.
     * Start a fresh transition before changing a hidden row. */
    page_pop();
    assert(ps_back && ps.x > 0 && ps.x <= 64);
    lv_timer_handler();
    assert(ps.drawn);
    slide_pixels();
    frame(400);
    page_new("Second", &p);
    page_push(p); frame(400);
    assert(ps_saved_page == songs && disp->snapshot_owner == songs);
    lv_draw_buf_t *stale = lv_draw_buf_dup(ps_saved);
    assert(stale);
    lv_label_set_text(v->parts[6].title, "Changed while covered");
    assert(!disp->snapshot_owner);
    slide_input(12, true);
    slide_input(91, true);
    assert(ps.dragging && ps.below == songs);
    /* The changed row must be present in the moving image itself. */
    lv_draw_buf_t *fresh = lv_snapshot_take(songs, LV_COLOR_FORMAT_RGB565);
    assert(fresh && fresh->header.stride == W * 2);
    assert(memcmp(stale->data, fresh->data, W * H * 2));
    assert(!memcmp(ps.buf[0]->data, fresh->data, W * H * 2));
    lv_draw_buf_destroy(stale);
    lv_draw_buf_destroy(fresh);
    saved = ps.buf[0];
    over = ps.buf[1];
    slide_input(333, true);
    slide_pixels();
    released = ps.x;
    slide_input(333, false);
    assert(ps.x == released);
    assert(ps_back && npages == depth + 1 && ps.buf[0] == saved && ps.buf[1] == over);
    frame(400);
    assert(!ps.page && !ps_saved && pages[depth] == songs && lv_obj_get_x(songs) == 0);
    scroll_check_pixels();

    /* Running low on memory while a page is open must also drop the
     * retained picture. In the fallback the actual pages follow Back. */
    page_new("Third", &p);
    page_push(p); frame(400);
    sl_mem_test_kb = 9000;
    slide_input(12, true); slide_input(81, true);
    assert(g_state == G_BACK && !ps.page && !ps_saved && lv_obj_get_x(p) == 69);
    slide_input(282, true); slide_input(282, false);
    frame(400);
    assert(npages == depth + 1 && lv_obj_get_x(songs) == 0);
    sl_mem_test_kb = 0;
    /* Two samples precede the first poll. The last 10 px cannot claim
     * Back, but all 20 px together must still disqualify the tap. */
    list_taps = 0;
    lv_indev_add_event_cb(touch, list_touch_event, LV_EVENT_CLICKED, NULL);
    t_sample(10, 400, true, test_tick + 4);
    t_sample(20, 400, true, test_tick + 16);
    list_poll(20, 400, true, 16);
    t_sample(30, 400, true, test_tick + 12);
    t_sample(0, 0, false, test_tick + 19);
    list_poll(0, 0, false, 24);
    assert(!list_taps && g_dragged && npages == depth + 1);
    lv_indev_remove_event_cb_with_user_data(touch, list_touch_event, NULL);
    frame(400);

    /* A whole stroke from the middle of a track does not belong to Back.
     * There was no movement after recognition to arm a playlist swipe. */
    int play = started, count = queued;
    int sy = 380;
    for (; sy < 500; sy += 8)
    {
        lv_obj_t *hit = lv_indev_search_obj(songs, &(lv_point_t){200, sy});
        if (hit && lv_obj_has_flag(hit, LV_OBJ_FLAG_USER_3)) break;
    }
    assert(sy < 500);
    t_sample(200, sy, true, test_tick + 1);
    t_sample(370, sy, true, test_tick + 24);
    t_sample(0, 0, false, test_tick + 47);
    list_poll(0, 0, false, 48);
    frame(400);
    assert(npages == depth + 1 && started == play && queued == count && !pl_visible() && !np_open);

    page_pop(); frame(500);
    assert(npages == depth);

    /* Use the actual press fade on a Music tile. The captured page
     * should be at rest and remain reusable after the release. */
    music_page(); frame(500);
    lv_obj_t *music = pages[npages - 1];
    lv_obj_t *label = find_label(music, "Songs");
    assert(label);
    lv_area_t a;
    lv_obj_get_coords(label, &a);
    int tx = (a.x1 + a.x2) / 2, ty = (a.y1 + a.y2) / 2;
    touch_at(tx, ty, true); frame(100); touch_at(tx, ty, false);
    for (int i = 0; i < 22; i++) frame(16);
    assert(npages == depth + 2 && ps_saved_page == music && disp->snapshot_owner == music);
    /* Only the first 28 px reached the UI before it took the pictures.
     * A short, fast flick still commits using the measured panel time. */
    slide_input(12, true); slide_input(40, true);
    assert(ps.dragging && ps.x == 28);
    t_sample(70, 380, true, test_tick + 8);
    t_sample(102, 380, true, test_tick + 16);
    t_sample(0, 0, false, test_tick + 22);
    g_t0 = sl_ms() - 230;
    list_poll(0, 0, false, 230);
    assert(ps_back && npages == depth + 1);
    frame(400);
    /* A whole edge gesture in one input batch uses the same recognizer. */
    t_sample(12, 380, true, test_tick + 1);
    t_sample(185, 380, true, test_tick + 38);
    t_sample(0, 0, false, test_tick + 45);
    list_poll(0, 0, false, 64);
    assert(ps_back && npages == depth);
    frame(400);

    /* The first 50 px happened before the initial poll. Include that
     * travel when classifying a short flick, and respect a slow stop. */
    for (int slow = 0; slow < 2; slow++)
    {
        lv_obj_t *body = page_new("Blank", &p);
        lv_obj_set_size(box(body), W - 40, H * 2);
        page_push(p); frame(400);
        t_sample(150, 380, true, test_tick + 1);
        t_sample(200, 380, true, test_tick + 60);
        list_poll(200, 380, true, 60);
        slide_input(215, true);
        assert(ps.dragging);
        int dt = slow ? 210 : 44;
        t_sample(250, 380, true, test_tick + dt - 3);
        t_sample(0, 0, false, test_tick + dt);
        list_poll(0, 0, false, dt);
        assert(ps_back == !slow && npages == depth + slow);
        frame(400);
        if (slow) { page_pop(); frame(400); }
    }
    /* A late first poll still owes every pixel since the original
     * contact. Also cover a complete middle swipe between polls. */
    for (int i = 0; i < 4; i++)
    {
        lv_obj_t *body = page_new("Blank", &p);
        lv_obj_set_size(box(body), W - 40, H * 2);
        page_push(p); frame(400);
        int y = i & 1 ? 78 : 380;
        t_sample(152, y, true, test_tick + 2);
        t_sample(212, y, true, test_tick + 25);
        if (i < 2)
        {
            list_poll(212, y, true, 25);
            t_sample(252, y, true, test_tick + 23);
            list_poll(252, y, true, 23);
            assert(ps.dragging && ps.x == 100);
            list_poll(252, y, true, 16);
            assert(ps.x > 100 && ps.x <= 100 + TOUCH_LEAD_PX);
            list_poll(252, y, true, 60);
            assert(ps.x == 100);
        }
        t_sample(322, y, true, test_tick + 48);
        t_sample(0, 0, false, test_tick + 71);
        list_poll(0, 0, false, 76);
        assert(npages == depth && ps_back);
        frame(400);
    }
    /* Without snapshots the live page also starts its animation from
     * the actual visible edge, even when the last report trails it. */
    sl_mem_test_kb = 9000;
    page_new("Fallback", &p);
    page_push(p); frame(400);
    slide_input(12, true);
    slide_input(112, true);
    slide_input(212, true);
    list_poll(212, 380, true, 16);
    int edge = lv_obj_get_x(p);
    assert(!ps.page && edge > 200 && edge <= 200 + TOUCH_LEAD_PX);
    slide_input(0, false);
    assert(npages == depth && lv_obj_get_style_x(p, 0) >= edge);
    frame(400);
    sl_mem_test_kb = 0;
    printf("PASS: page slide pacing, pixels, gesture cancellation, hidden changes, commit and low memory.\n");
}

/* Start moving before either the opening or the closing picture settles. */
static void list_during_slide(void)
{
    list_taps = 0;
    lv_indev_add_event_cb(touch, list_touch_event, LV_EVENT_CLICKED, NULL);
    songs_page();
    frame(48);
    assert(ps.page);
    lv_obj_t *body = top_body();
    assert(list_flick(body, 1, 32, 0, 8) == 2000 && !ps.page);
    frame(48);
    assert(list_flick(body, 1, 32, 6, 8) > 2000);
    for (int i = 0; i < 4; i++) frame(16);
    list_rest(body, 0);
    albums_page();
    frame(400);
    page_pop();
    frame(48);
    assert(ps.page && ps_back);
    assert(list_flick(body, 1, 32, 0, 8) == 2000 && !ps.page);
    list_rest(body, 0);
    page_pop(); frame(400);
    songs_page(); frame(64);
    list_sample(420, true, 16);
    list_sample(420, false, 12);
    assert(!ps.page && !list_taps);
    list_sample(420, true, 16);
    list_sample(420, false, 12);
    assert(list_taps == 1);
    lv_indev_remove_event_cb_with_user_data(touch, list_touch_event, NULL);
    page_pop(); frame(400);
}

/* The wallpaper must not move with the grid. Check both full-width scroll
 * damage and narrower changes to a single tile, including editing. */
static void list_photo_tiles(void)
{
    global_settings.sloppy_home_style = 1;
    global_settings.sloppy_home_wallpaper = 7;
    appearance_reload((void *)2);
    for (int i = 0; i < 80; i++) frame(16);
    assert(mt.grid && scroll_cache.grid == mt.grid);
    scroll_swipes(mt.body, true);
    scroll_check_strips(mt.body);
    int paints = 0;
    lv_obj_t *tile = mt.slot[0].obj;
    lv_obj_add_event_cb(tile, scroll_painted, LV_EVENT_DRAW_MAIN, &paints);
    lv_obj_invalidate(mt.body);
    frame(16);
    paints = 0;
    lv_obj_scroll_by(mt.body, 0, -4, LV_ANIM_OFF);
    frame(16);
    assert(!paints);
    scroll_check_pixels();
    lv_obj_remove_event_cb(tile, scroll_painted);
    mt_veil(tile, true);
    frame(48); scroll_check_pixels();
    mt_veil(tile, false);
    frame(400); scroll_check_pixels();
    mt_edit_enter(0);
    frame(400);
    assert(!disp->scroll_cache);
    mt_edit_exit();
    frame(400);
    lv_obj_invalidate(mt.body);
    frame(32); scroll_check_pixels();
    assert(scroll_cache.grid == mt.grid);
    global_settings.sloppy_home_wallpaper = 0;
}

/* A re-touch on a moving artist list should never start a press
 * animation. A fresh tap and hold still belong to the real artist row. */
static void artist_contacts(struct row_view *v)
{
    int depth = npages;
    lv_obj_t *body = v->body;
    list_rest(body, 4096);
    assert(list_flick(body, 1, 40, 0, 8) == 2500);
    frame(64);
    int before = lv_obj_get_scroll_y(body), y = 380;
    lv_obj_t *row = NULL;
    for (; y < 520; y += 16)
    {
        row = lv_indev_search_obj(pages[npages - 1], &(lv_point_t){178, y});
        if (row && lv_obj_get_parent(row) == v->host) break;
    }
    assert(row && lv_obj_get_parent(row) == v->host);
    list_sample(y, true, 12);
    assert(finger.brake && !lv_obj_has_state(row, LV_STATE_PRESSED | LV_STATE_FOCUSED));
    list_sample(y - 6, true, 16);
    assert(lv_obj_get_scroll_y(body) == before + 6);
    list_sample(0, false, 8);
    assert(!lv_indev_get_scroll_obj(touch) && npages == depth);
    list_sample(y, true, 16);
    frame(48);
    assert(!lv_obj_has_state(row, LV_STATE_PRESSED));
    frame(48);
    assert(lv_obj_has_state(row, LV_STATE_PRESSED));
    frame(420);
    assert(acts_open_now);
    list_sample(0, false, 16);
    acts_close(); frame(400);
    assert(!acts_open_now && npages == depth);
    list_sample(y, true, 16);
    list_sample(0, false, 32);
    frame(400);
    assert(npages == depth + 1);
    page_pop(); frame(400);
    assert(npages == depth);
    list_rest(body, 0);
}

/* The chip's own positions reach the trail between the driver's. The list
 * must follow the trail, never fall back to the driver's older position,
 * and stop under a finger that stopped. */
static void list_full_rate(lv_obj_t *body)
{
    for (int flip = 0; flip < 2; flip++)
    {
        sl_flip_apply(flip);
        for (int phase = 0; phase < 11; phase += 2)
        {
            list_rest(body, 4096);
            uint32_t origin = test_tick - phase;
            int next = 0, raw = 0, driver = 0, last = 0;
            for (int t = 0; t <= 128; t += 16)
            {
                for (; next * 11 <= t + phase; next++)
                {
                    raw = flip ? H - 1 - 640 + next * 33 : 640 - next * 33;    /* 3,000 px/s */
                    if (!(next & 1)) driver = raw;
                    t_sample(178, raw, true, origin + next * 11);
                }
                list_poll(178, driver, true, t ? 16 : 0);
                int y = lv_obj_get_scroll_y(body) - 4096;
                if (t >= 48) assert(y - last >= 44 && y - last <= 52);
                last = y;
            }
            /* At rest: one more position, the same. No drift, no glide. */
            t_sample(178, raw, true, test_tick + 16);
            list_poll(178, raw, true, 16);
            assert(lv_obj_get_scroll_y(body) == 4096 + 640 - (flip ? H - 1 - raw : raw));
            list_poll(178, raw, true, 80);
            list_sample(0, false, 16);
            assert(!lv_indev_get_scroll_obj(touch));
        }
    }
    sl_flip_apply(false);
    list_rest(body, 0);
}

/* Catch a glide on a real track, then try its menu and both swipe
 * directions after enough scrolling to have recycled every row. */
static void song_contacts(struct song_list_view *v)
{
    lv_obj_t *body = v->body;
    int depth = npages, play = started;
    list_rest(body, 4096);
    assert(list_flick(body, 1, 40, 0, 8) == 2500);
    frame(64);
    int before = lv_obj_get_scroll_y(body), y = 380;
    lv_obj_t *row = NULL;
    for (; y < 520; y += 16)
    {
        row = lv_indev_search_obj(pages[depth - 1], &(lv_point_t){178, y});
        if (row && lv_obj_get_parent(row) == v->host) break;
    }
    assert(row && lv_obj_get_parent(row) == v->host);
    list_sample(y, true, 12);
    assert(finger.brake && !lv_obj_has_state(row, LV_STATE_PRESSED | LV_STATE_FOCUSED));
    frame(100);
    assert(!lv_obj_has_state(row, LV_STATE_PRESSED | LV_STATE_FOCUSED));
    list_sample(y - 6, true, 16);
    assert(lv_obj_get_scroll_y(body) == before + 6);
    list_sample(0, false, 8);
    assert(npages == depth && started == play && !acts_open_now && !sel_on());
    list_rest(body, 28 * SL_ROW_PITCH + lv_obj_get_y(v->host));
    int k = 31, slot = k % 14, track = v->tracks[k];
    assert(v->indexes[slot] == k);
    row = v->rows[slot];
    lv_area_t a;
    lv_obj_get_coords(row, &a);
    y = (a.y1 + a.y2) / 2;
    lv_obj_t *more = v->parts[slot].more;
    lv_obj_get_coords(more, &a);
    int x = (a.x1 + a.x2) / 2;
    touch_at(x, y, true);
    assert(!lv_obj_has_state(more, LV_STATE_PRESSED | LV_STATE_FOCUSED));
    touch_at(x, y, false);
    frame(400);
    assert(acts_open_now && acts_track == track);
    acts_close(); frame(400);
    /* Right from the left quarter of a row goes back, at any slant the row
     * would take for a swipe. Further in it is the row's own, unless the
     * finger was so fast that it must have come off the edge. */
    static const struct { int x, ms, dx[2], dy[2]; bool back; } swipes[] = {
        {  20, 23, { 30, 70 }, {  2,  4 }, true },
        {  60, 23, { 30, 70 }, {  2,  4 }, true },
        { 112, 23, { 30, 70 }, { 14, 24 }, true },
        {  70, 23, { 10, 52 }, {  9, 11 }, true },      /* too steep at first */
        { 150, 23, { 30, 70 }, {  2,  4 }, false },
        { 150, 12, { 60, 130 }, { 2,  4 }, true },
        { 220, 12, { 60, 130 }, { 2,  4 }, false },
    };
    for (int flip = 0; flip < 2; flip++)
    {
        sl_flip_apply(flip);
        for (unsigned i = 0; i < ARRAYLEN(swipes); i++)
        {
            int px = swipes[i].x, py = y;
            for (int s = 0; s < 3; s++)
            {
                if (s) { px = swipes[i].x + swipes[i].dx[s - 1]; py = y + swipes[i].dy[s - 1]; }
                int rx = flip ? W - 1 - px : px, ry = flip ? H - 1 - py : py;
                t_sample(rx, ry, true, test_tick + swipes[i].ms);
                list_poll(rx, ry, true, swipes[i].ms);
            }
            assert(g_state == (swipes[i].back ? G_BACK : G_LVGL));
            assert((sw_state == SW_DRAG) == !swipes[i].back);
            /* return, and let go: nothing happens either way */
            int rx = flip ? W - 1 - swipes[i].x : swipes[i].x, ry = flip ? H - 1 - py : py;
            for (int k = 0; k < 4; k++) { t_sample(rx, ry, true, test_tick + 40); list_poll(rx, ry, true, 40); }
            t_sample(rx, ry, false, test_tick + 40); list_poll(rx, ry, false, 40);
            frame(500);
            assert(npages == depth && !sw_busy() && !pl_visible() && started == play && !sel_on());
            /* What Back took from a row must not linger for the next touch. */
            t_sample(rx, ry, true, test_tick + 16); list_poll(rx, ry, true, 16);
            assert(sw_tracking() && sw_row == row);
            t_sample(rx, ry - 30, true, test_tick + 23); list_poll(rx, ry - 30, true, 23);
            assert(!sw_tracking());
            t_sample(rx, ry - 30, false, test_tick + 90); list_poll(rx, ry - 30, false, 90);
            list_rest(body, 28 * SL_ROW_PITCH + lv_obj_get_y(v->host));
        }
    }
    sl_flip_apply(false);
    /* Only a song shares its edge. A book's page or a drawing, which carry
     * the same mark for a sideways swipe of their own, keep theirs whole. */
    lv_obj_t *book = box(pages[depth - 1]);
    lv_obj_add_flag(book, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_USER_3 | LV_OBJ_FLAG_IGNORE_LAYOUT);
    lv_obj_set_size(book, W, 200); lv_obj_set_pos(book, 0, 300);
    frame(40);
    for (int start = 60; start >= 20; start -= 40)
    {
        for (int s = 0; s < 3; s++) { t_sample(start + 30 * s, 400, true, test_tick + 23); list_poll(start + 30 * s, 400, true, 23); }
        assert(!g_on_song && g_state == (start < BACK_EDGE ? G_BACK : G_LVGL));
        for (int k = 0; k < 4; k++) { t_sample(start, 400, true, test_tick + 40); list_poll(start, 400, true, 40); }
        t_sample(start, 400, false, test_tick + 40); list_poll(start, 400, false, 40); frame(500);
    }
    lv_obj_delete(book); frame(80);
    assert(npages == depth && !sw_busy() && !pl_visible());
    /* Left is the queue's from anywhere on the row. */
    touch_at(60, y, true); touch_at(40, y, true); touch_at(4, y, true);
    assert(sw_state == SW_DRAG && sw_side == -1);
    touch_at(60, y, true); touch_at(60, y, false); frame(400);
    assert(sw_state == SW_IDLE && started == play);
    for (int side = -1; side <= 1; side += 2)
    {
        touch_at(200, y, true);
        assert(!lv_obj_has_state(row, LV_STATE_PRESSED | LV_STATE_FOCUSED));
        touch_at(200 + side * 20, y, true);
        touch_at(200 + side * 56, y, true);
        assert(sw_state == SW_DRAG && sw_track == track && sw_side == side && !sw_armed);
        touch_at(200 + side * 56, y, false);
        frame(400);
        assert(sw_state == SW_IDLE && !pl_visible() && started == play && !sel_on());
    }
    list_sample(y, true, 16);
    frame(48);
    assert(!lv_obj_has_state(row, LV_STATE_PRESSED));
    frame(48);
    assert(lv_obj_has_state(row, LV_STATE_PRESSED));
    frame(420);
    assert(sel_on() && sel_has(track) && sel_count == 1);
    list_sample(0, false, 16);
    sel_end(); frame(400);
    assert(!sel_on() && started == play && npages == depth);

    /* A slow start is already moving by the time press feedback is
     * due. Crossing to or from the touched song must not eat the drag. */
    list_rest(body, 26 * SL_ROW_PITCH + lv_obj_get_y(v->host));
    row = v->rows[slot];
    lv_obj_get_coords(row, &a);
    y = (a.y1 + a.y2) / 2;
    before = lv_obj_get_scroll_y(body);
    list_sample(y, true, 16);
    for (int i = 1; i <= 5; i++) list_sample(y - i, true, 16);
    assert(!lv_obj_has_state(row, LV_STATE_PRESSED | LV_STATE_FOCUSED));
    int saved = np_love_track;
    assert(saved != track);
    for (int i = 1; i <= 9; i++)
    {
        list_sample(y - 45 * i, true, 16);
        assert(lv_obj_get_scroll_y(body) == before + i * 45);
        if (i == 2 || i == 5)
        {
            int was = np_love_track;
            np_love_track = i == 2 ? track : saved;
            song_lists_mark(was, np_love_track);
            assert(v->rows[slot] == row && !!v->parts[slot].playing == (i == 2));
        }
    }
    list_sample(0, false, 8);
    assert(lv_indev_get_scroll_velocity_y(touch) < 0 && started == play);
    list_rest(body, 0);
}

/* At the same instant, the reused rows must look like freshly built ones. */
static void song_fresh_paint(struct song_list_view *v)
{
    static uint16_t before[W * H];
    test_sc_tick(NULL);
    scroll_check_pixels();
    memcpy(before, pixels, sizeof before);
    for (int i = 0; i < 14; i++) v->indexes[i] = -1;
    song_list_bind(v);
    test_sc_tick(NULL);
    scroll_check_pixels();
    assert(!memcmp(before, pixels, sizeof before));
}

/* A duplicated track in a custom list must play from the copy tapped. */
static void song_positions(void)
{
    int order[64];
    for (int i = 0; i < 64; i++) order[i] = 100 - i;
    order[7] = order[36];
    lv_obj_t *p, *body = page_new("Songs", &p);
    struct song_list_view *v = song_list(body, order, 64, SL_LIST_CUSTOM);
    page_push(p); frame(500);
    int k = 36, slot = k % 14;
    lv_obj_t *title = v->parts[slot].title;
    list_rest(body, 33 * SL_ROW_PITCH + lv_obj_get_y(v->host));
    assert(v->indexes[slot] == k && v->parts[slot].title == title);
    assert(!strcmp(lv_label_get_text(title), sl_lib.tracks[order[k]].title));
    song_fresh_paint(v);
    lv_area_t a;
    lv_obj_get_coords(v->rows[slot], &a);
    int y = (a.y1 + a.y2) / 2;
    list_sample(y, true, 16);
    list_sample(0, false, 32);
    frame(500);
    assert(started == k && queued == 64);
    if (np_open) np_hide(0);
    frame(400);
    page_pop(); frame(500);

    /* With enough disc headings, the scroll offset divided by the row
     * pitch alone can exceed the entire album's track count. */
    struct sl_album saved = sl_lib.albums[0];
    for (int i = 0; i < 64; i++)
    {
        order[i] = 100 - i;
        sl_lib.tracks[order[i]].disc = i / 2 + 1;
    }
    sl_lib.albums[0].tracks = order;
    sl_lib.albums[0].n_tracks = 64;
    album_page(0); frame(500);
    v = pm_songs(pages[npages - 1]);
    assert(v && v->heads);
    list_rest(v->body, song_row_y(v, 54) + lv_obj_get_y(v->host));
    song_fresh_paint(v);
    k = 56; slot = k % 14;
    assert(v->indexes[slot] == k);
    lv_obj_get_coords(v->rows[slot], &a);
    y = (a.y1 + a.y2) / 2;
    list_sample(y, true, 16);
    assert(!lv_obj_has_state(v->rows[slot], LV_STATE_PRESSED | LV_STATE_FOCUSED));
    list_sample(0, false, 32);
    frame(500);
    assert(started == k && queued == 64);
    if (np_open) np_hide(0);
    frame(400);
    page_pop(); frame(500);
    sl_lib.albums[0] = saved;
}

/* The queued image must reach the moving picture, not just the live
 * object that replaces it. Exercise a cold arrival on each album route. */
static void album_slide_checks(void)
{
    int depth = npages;
    bool badges = global_settings.sloppy_album_badges;
    global_settings.sloppy_album_badges = true;
    assert(tg_ready());
    for (int kind = 0; kind < 5; kind++)
    {
        test_sc_tick(NULL);
        if (kind == 0) albums_page();
        if (kind == 1) artist_page(0);
        if (kind == 2) tartist_page(0);
        if (kind == 3) album_page(0);
        if (kind == 4) songs_page();
        assert(ps.page && test_sc_n);
        lv_timer_pause(test_sc_timer);
        int queued = 0;
        for (int i = 0; i < test_sc_n; i++) queued += test_sc[i].ready != NULL;
        assert(queued && (kind || queued < test_sc_n));  /* off-screen rows wait */
        if (kind == 3) frame(112);     /* arrives late, with part of the cover in view */
        static uint16_t before[W * H];
        memcpy(before, ps.buf[1]->data, sizeof before);
        test_sc_tick(NULL);
        assert(memcmp(before, ps.buf[1]->data, sizeof before));
        if (kind == 3)
        {
            assert(ps.n_covers == 1);
            frame(64);
            assert(ps.page);
            frame(48);
        }
        else
        {
            /* The clipped updates must match a clean draw, including
             * rounded corners, badges and the partly visible last row. */
            lv_draw_buf_t *full = lv_snapshot_take(ps.page, LV_COLOR_FORMAT_RGB565);
            assert(full && !memcmp(full->data, ps.buf[1]->data, sizeof before));
            lv_draw_buf_destroy(full);
            assert(!ps.n_covers);
            frame(300);
        }
        assert(!ps.page && !ps.n_covers);
        lv_timer_resume(test_sc_timer);
        page_pop(); frame(400);
        assert(npages == depth);
    }

    /* Back can be held in one place long after a normal slide ends.
     * Both sides still need their covers, even if Back is cancelled. */
    test_sc_tick(NULL);
    artist_page(0);
    lv_timer_pause(test_sc_timer);
    frame(400);
    album_page(0);
    frame(400);
    slide_input(12, true);
    slide_input(240, true);
    frame(500);
    assert(ps.dragging && ps.x == 228);
    uint16_t left = pixels[380 * W + 60], right = pixels[220 * W + 452];
    test_sc_tick(NULL);
    frame(SL_T_FAST + 16);
    assert(ps.dragging && ps.x == 228);
    assert(left != pixels[380 * W + 60] && right != pixels[220 * W + 452]);
    slide_pixels();
    slide_input(24, true);
    slide_input(24, false);
    frame(400);
    assert(!ps.page && !ps.n_covers && npages == depth + 2);
    lv_timer_resume(test_sc_timer);
    page_pop(); frame(400);
    page_pop(); frame(400);
    global_settings.sloppy_album_badges = badges;
    printf("PASS: album grid, both artist lists, album detail and Songs show covers during the slide.\n");
}

/* The first step of a fast glide can retire the pressed album while
 * LVGL is still handling the lift. The list must keep the throw. */
static void album_release_recycle(void)
{
    int theme = global_settings.sloppy_theme;
    global_settings.sloppy_theme = 3;  /* Zule's short, three-across rows */
    appearance_reload((void *)2); frame(500);
    albums_page(); frame(500);
    struct album_grid_view *v = album_view;
    lv_area_t host;
    lv_obj_get_coords(v->host, &host);
    int row = 20, k = row * av_cols() + 1, slot = k % av_slots();
    int start = lv_obj_get_scroll_y(v->body) + host.y1 + row * av_row() - 390;
    list_rest(v->body, start);
    assert(v->indexes[slot] == k);
    assert(lv_indev_search_obj(lv_screen_active(), &(lv_point_t){178, 460}) == v->cells[slot]);

    list_sample(460, true, 16);
    for (int i = 1; i <= 6; i++) list_sample(460 - 70 * i, true, 11);
    assert(lv_obj_get_scroll_y(v->body) == start + 420 && v->indexes[slot] == k);
    list_sample(0, false, 30);
    int at_lift = lv_obj_get_scroll_y(v->body);
    assert(at_lift > start + 420 && v->indexes[slot] != k);
    assert(lv_indev_get_scroll_obj(touch) == v->body && lv_indev_get_scroll_velocity_y(touch) < 0);
    frame(16);
    assert(lv_obj_get_scroll_y(v->body) > at_lift);

    list_rest(v->body, 0);
    page_pop(); frame(500);
    global_settings.sloppy_theme = theme;
    appearance_reload((void *)2); frame(500);
}

static void album_grid_checks(void)
{
    struct album_grid_view *v = album_view;
    lv_obj_t *body = v->body;
    list_rest(body, 0);
    frame(200);
    lv_obj_t *cell = v->cells[0], *art = lv_obj_get_child(cell, 0);
    lv_obj_t *first = lv_obj_get_child(art, 0);
    assert(first);
    lv_obj_t *img = lv_obj_check_type(first, &lv_image_class) ? first : lv_obj_get_child(art, 1);
    assert(img && lv_obj_check_type(img, &lv_image_class));
    int paints = 0;
    lv_obj_add_event_cb(art, scroll_painted, LV_EVENT_DRAW_MAIN, &paints);
    lv_obj_add_flag(img, LV_OBJ_FLAG_HIDDEN);
    lv_obj_invalidate(body); frame(16);
    assert(paints);
    lv_obj_remove_flag(img, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_style_image_opa(img, LV_OPA_50, 0);
    paints = 0;
    lv_obj_invalidate(body); frame(16);
    assert(paints);
    lv_obj_set_style_image_opa(img, LV_OPA_COVER, 0);
    paints = 0;
    lv_obj_invalidate(body); frame(16);
    assert(!paints);
    /* A loaded image should be identical with the placeholder painted
     * too. This comparison does not depend on the row cache. */
    static uint16_t seen[W * H];
    memcpy(seen, pixels, sizeof seen);
    lv_obj_remove_event_cb(art, album_underlay);
    if (first != img) lv_obj_remove_event_cb(first, album_underlay);
    lv_obj_invalidate(body);
    lv_display_refr_timer(lv_display_get_refr_timer(disp));
    assert(paints && !memcmp(seen, pixels, sizeof seen));
    lv_obj_remove_event_cb(art, scroll_painted);
    list_rest(body, 4096);
    assert(!hinted_count);
    list_sample(540, true, 16);
    list_sample(470, true, 16);
    lv_area_t window, next;
    lv_obj_get_coords(body, &window);
    assert(hinted_count == av_cols());
    lv_obj_get_coords(hinted_covers[0], &next);
    assert(next.y1 > window.y2 && next.y1 <= window.y2 + av_row());
    int calls = hint_calls;
    lv_obj_t *first_hint = hinted_covers[0];
    list_sample(469, true, 96);
    assert(hint_calls > calls && hinted_covers[0] == first_hint);
    list_sample(532, true, 16);
    assert(hinted_count == av_cols());
    lv_obj_get_coords(hinted_covers[0], &next);
    assert(next.y2 < window.y1 && next.y2 >= window.y1 - av_row());
    list_sample(0, false, 120);
    list_rest(body, 0);
    assert(!hinted_count);
    printf("PASS: album placeholders, loaded pixels and one-row directional read-ahead.\n");
}

/* Joining Arabic letters must not touch other scripts, and still cuts a
 * text at a byte that is not UTF-8. */
static void text_joining(void)
{
    char out[64];
    lv_text_ap_proc("سلام", out);
    assert(!strcmp(out, "\ufeb3\ufefc\ufee1") && lv_text_ap_calc_bytes_count("سلام") >= sizeof "\ufeb3\ufefc\ufee1");
    const char *plain = "Crème, Жар, 東京, שלום";
    lv_text_ap_proc(plain, out);
    assert(!strcmp(out, plain) && lv_text_ap_calc_bytes_count(plain) == strlen(plain) + 1);
    lv_text_ap_proc("caf\xe9 noir", out);
    assert(!strcmp(out, "caf"));
}

static void scroll_tests(void)
{
    text_joining();
    sl_direct_ok = true;
    sl_set_rotation(LV_DISPLAY_ROTATION_0);
    lv_indev_set_scroll_throw(touch, 6);
    sl_power_state_init(&sl_power, sl_ms());
    sl_power_apply();
    lib_state = SL_LIB_READY;
    /* Only warm large script packs for a library that needs them. */
    const char *saved_title = sl_lib.albums[0].title;
    sl_mem_test_kb = 24576;
    sl_text_step = 0;
    assert(!xf_album_idle(++lib_epoch));
    sl_lib.albums[0].title = "東京";
    sl_mem_test_kb = sl_mem_floor_kb() + 512;
    assert(!xf_album_idle(++lib_epoch));
    assert(!xf_packs[XF_CJK].mem && !xf_packs[XF_CJK + 1].mem);
    sl_mem_test_kb = 24576;
    assert(xf_album_idle(++lib_epoch) && xf_packs[XF_CJK].mem);
    assert(xf_album_idle(lib_epoch) && xf_packs[XF_CJK + 1].mem);
    assert(!xf_album_idle(lib_epoch) && !xf_packs[XF_CJK + 2].mem);
    sl_lib.albums[0].title = saved_title;
    sl_mem_test_kb = 0;
    lib_epoch++;
    test_status = AUDIO_STATUS_PLAY;
    test_track.title = "Blue Hours";
    test_track.artist = "Mira Sol";
    test_track.length = 240000;
    strlcpy(test_track.path, TP(2), sizeof test_track.path);
    test_real_art = true;
    global_settings.sloppy_text_size = sl_text_step = 1;
    qp_build();
    qp_warmup(lv_timer_create(qp_warmup, 1000, NULL));
    assert(qp_sharp_px);
    santa_pretend = 10;
    holiday_apply(1);
    const char *homes[] = { "Cards", "Tiles", "List" };
    for (int i = 0; i < 3; i++)
    {
        global_settings.sloppy_home_style = i;
        appearance_reload((void *)2);
        mini_update();
        assert(npages == 1 && ptr.page == pages[0]);
        scroll_measure(ptr.body, homes[i]);
        list_contacts(ptr.body);
        if (i == 0)
        {
            scroll_bounce(ptr.body);
            devhud_show(true);
            frame(16);
            scroll_swipes(ptr.body, true);
            devhud_show(false);
        }
        if (mt.page == pages[0])
        {
            /* Keep the clock live, but do not start a decorative flip. */
            touch_at(200, 610, true);
            touch_at(200, 586, true);
            assert(lv_indev_get_scroll_obj(touch) == mt.body);
            int ticks = mt.ticks;
            mt.last_min = -1;
            mt_tick(NULL);
            assert(mt.ticks == ticks && mt.last_min >= 0);
            touch_at(200, 586, false);
            for (int j = 0; j < 60; j++) frame(16);
            assert(!lv_indev_get_scroll_obj(touch));
            ticks = mt.ticks;
            mt_tick(NULL);
            assert(mt.ticks == ticks + 1);
        }
    }
    holiday_apply(0);
    list_photo_tiles();
    /* Thin diagonal icon strokes near the bottom of Cards. */
    global_settings.sloppy_home_style = 0;
    global_settings.sloppy_text_size = sl_text_step = 0;
    appearance_reload((void *)2);
    for (int i = 0; i < 60; i++) frame(16);
    lv_obj_scroll_to_y(ptr.body, 1100, LV_ANIM_OFF);
    frame(16);
    scroll_check_strips(ptr.body);
    /* The panel takes back the sharp copy. No list may write into it. */
    qp_glass_capture();
    assert(qp_glass_ok && !disp->scroll_cache && !memcmp(qp_sharp_px, pixels, sizeof pixels));
    qp_drag_to(360);
    frame(16);
    assert(!disp->scroll_cache && !memcmp(qp_sharp_px + 400*W, pixels + 400*W, 400*W*2));
    qp_close_to(-440);
    frame(500);
    qp_glass_at -= 1100;
    global_settings.sloppy_home_wallpaper = 2;
    global_settings.sloppy_text_size = sl_text_step = 1;
    appearance_reload((void *)2);
    frame(700);
    assert(!disp->scroll_cache);       /* wallpaper stays fixed while cards move */
    songs_page();
    lv_obj_t *songs = lv_obj_get_child(pages[npages-1], 1);
    scroll_measure(songs, "Songs");
    scroll_rail(songs);
    /* A row can change without scrolling. Its old pixels must not return. */
    lv_obj_t *title = find_label(songs, "After the Rain");
    assert(title);
    lv_label_set_text(title, "New title");
    frame(16);
    scroll_check_pixels();
    lv_obj_scroll_by(songs, 0, -1, LV_ANIM_OFF);
    frame(16);
    scroll_check_pixels();
    page_pop(); frame(500);
    sl_files_page("/Huge", 0);
    scroll_measure(lv_obj_get_child(pages[npages-1], 1), "Files");
    page_pop(); frame(500);
    c_scale_lib();
    list_during_slide();
    page_layout_checks();
    slide_first_flip();
    slide_checks();
    album_slide_checks();
    songs_page(); frame(500);
    song_contacts(pm_songs(pages[npages - 1]));
    list_contacts(top_body());
    list_glides(top_body(), "Songs");
    list_continuation(top_body());
    list_latency(top_body());
    list_lift_picture(top_body());
    follow_inputs(top_body());
    list_full_rate(top_body());
    page_pop(); frame(500);
    albums_page(); frame(500);
    album_grid_checks();
    scroll_measure(album_view->body, "Albums");
    list_contacts(album_view->body);
    list_glides(album_view->body, "Albums");
    list_continuation(album_view->body);
    list_latency(album_view->body);
    page_pop(); frame(500);
    album_release_recycle();
    artists_page();
    scroll_measure(artists_view->body, "Artists");
    artist_contacts(artists_view);
    list_contacts(artists_view->body);
    list_glides(artists_view->body, "Album artists");
    list_continuation(artists_view->body);
    list_latency(artists_view->body);
    page_pop(); frame(500);
    tartists_page(); frame(500);
    artist_contacts(tartists_view);
    list_contacts(tartists_view->body);
    list_glides(tartists_view->body, "Artists");
    list_continuation(tartists_view->body);
    list_latency(tartists_view->body);
    page_pop(); frame(500);
    song_positions();
    c_scale_done();
    printf("PASS: track re-touch, hold, menu, sideways swipes and duplicate playlist positions.\n");
    printf("PASS: Artists and Album artists track a re-touch without highlighting, tap and hold still work.\n");
    printf("PASS: follow-up flicks, lift noise, reversals, early moves, slides and photo Tiles.\n");
    system_page();
    scroll_measure(lv_obj_get_child(pages[npages-1], 1), "Settings");
    scroll_backgrounds(lv_obj_get_child(pages[npages-1], 1));
    scroll_catch_bounce(lv_obj_get_child(pages[npages-1], 1));
    sl_set_rotation(LV_DISPLAY_ROTATION_90);
    assert(!disp->scroll_cache && !sl_direct);
    sl_set_rotation(LV_DISPLAY_ROTATION_0);
    frame(500);
    assert(disp->scroll_cache);
    /* Dots and descenders can extend past the nominal line box. */
    global_settings.sloppy_language = 5;
    global_settings.sloppy_text_size = sl_text_step = 3;
    appearance_reload((void *)1);
    for (int i = 0; i < 60; i++) frame(16);
    scroll_check_strips(lv_obj_get_child(pages[npages-1], 1));
    sl_mem_release("scroll test", false);
    assert(!qp_sharp_px && !disp->scroll_cache);
    scroll_swipes(lv_obj_get_child(pages[npages-1], 1), true);
    /* At 8 MiB free over Bluetooth, re-arm on wake, without having
     * to open Control Center. Below the playback floor, stay live. */
    sl_test_out_bt = true;
    sl_mem_test_kb = 8192;
    sl_power_wake_pending = true;
    sl_power_finish_wake();
    assert(qp_sharp_px && !qp_glass_px && disp->scroll_cache);
    sl_mem_test_kb = sl_mem_floor_kb() + 500;
    assert(!qp_buffers("scroll test") && !disp->scroll_cache);
    scroll_cache_reserve(sl_mem_test_kb);
    scroll_cache_reserve(-100);
    assert(!qp_sharp_px);
    printf("PASS: tracking, pixel reuse, overscroll, overlays, rotation, timing and low-memory wake.\n");
}
