/* Timed touch and gesture checks using the simulator input queue. */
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

static void slide_checks(void)
{
    int depth = npages;
    songs_page(); frame(400);
    lv_obj_t *songs = pages[depth], *p;
    /* Back also works with only live pages under memory pressure. */
    page_new("Third", &p);
    page_push(p); frame(400);
    sl_mem_test_kb = 9000;
    slide_input(12, true); slide_input(81, true);
    assert(g_state == G_BACK && !ps.page && lv_obj_get_x(p) == 69);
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

    music_page(); frame(500);
    lv_obj_t *music = pages[npages - 1];
    lv_obj_t *label = find_label(music, "Songs");
    assert(label);
    lv_area_t a;
    lv_obj_get_coords(label, &a);
    int tx = (a.x1 + a.x2) / 2, ty = (a.y1 + a.y2) / 2;
    touch_at(tx, ty, true); frame(100); touch_at(tx, ty, false);
    for (int i = 0; i < 22; i++) frame(16);
    assert(npages == depth + 2 && pages[depth] == music);
    /* A short, fast flick still commits using the measured panel time. */
    slide_input(12, true); slide_input(40, true);
    assert(g_state == G_BACK && lv_obj_get_x(pages[npages - 1]) == 28);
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
        assert(g_state == G_BACK);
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
            assert(g_state == G_BACK && lv_obj_get_x(p) == 100);
            list_poll(252, y, true, 16);
            assert(lv_obj_get_x(p) > 100 && lv_obj_get_x(p) <= 100 + TOUCH_LEAD_PX);
            list_poll(252, y, true, 60);
            assert(lv_obj_get_x(p) == 100);
        }
        t_sample(322, y, true, test_tick + 48);
        t_sample(0, 0, false, test_tick + 71);
        list_poll(0, 0, false, 76);
        assert(npages == depth && ps_back);
        frame(400);
    }
    /* Continue from the visible edge even when the last report trails it. */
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
    printf("PASS: Back gesture direction, endpoints, release, interruption and low memory.\n");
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

static void scroll_tests(void)
{
    sl_direct_ok = false;
    sl_set_rotation(LV_DISPLAY_ROTATION_0);
    lv_indev_set_scroll_throw(touch, 6);
    sl_power_state_init(&sl_power, sl_ms());
    sl_power_apply();
    lib_state = SL_LIB_READY;
    test_real_art = true;
    test_status = 0;
    global_settings.sloppy_text_size = sl_text_step = 1;
    qp_build();
    qp_warmup(lv_timer_create(qp_warmup, 1000, NULL));
    holiday_apply(0);
    global_settings.sloppy_home_wallpaper = 0;
    appearance_reload((void *)2);
    frame(700);
    list_contacts(ptr.body);
    c_scale_lib();
    list_during_slide();
    slide_checks();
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
    list_contacts(album_view->body);
    list_glides(album_view->body, "Albums");
    list_continuation(album_view->body);
    list_latency(album_view->body);
    page_pop(); frame(500);
    artists_page();
    frame(500);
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
    puts("PASS: contact timing, re-touch, flicks, reversals, Back, row focus and track changes.");
}
