/* The panel can report both ends of a flick between two LVGL reads.
 * Keep the path for deciding tap vs. drag and the last few samples for
 * lift speed. Only the origin and newest point need to reach the list. */
struct touch_point { int x, y; uint32_t ms; };
struct touch_sample {
    int16_t y, stroke;  /* signed travel since the last turn, at most one screen */
    uint32_t ms;
};
static struct {
    bool down, list, header, brake, moved;
    bool awaiting_motion;
    int x0, y0, x, y, incoming;
    unsigned count, reports;
    struct touch_point points[3];
    int ahead;    /* visual y minus raw y in display coordinates */
    struct touch_sample speed[10];
    uint32_t press, lift;
    uint32_t shown, shown_ms;   /* when the list last took a sample, and that sample's own time */
    enum { PATH_NONE, PATH_MOVE, PATH_LIFT } pending;
} finger;

static void touch_path_forget(void)
{
    tap_trail_at = button_touch_trail_end();
    memset(&finger, 0, sizeof finger);
}

static lv_obj_t *sliding_page(void);
static void ps_end(void);

/* Only ordinary, vertically scrolling pages. Leave controls, overlays,
 * games and the index rail to their own gesture recognisers. */
static bool touch_on_list(int x, int y)
{
    if (!npages || nav_contact_blocked || sl_power_hides_ui() || sv_shown() ||
        lv_display_get_rotation(disp) != LV_DISPLAY_ROTATION_0 ||
        overlay_visible() || cf_is_open() || po_is_open()) return false;
    if (sl_flipped) { x = W - 1 - x; y = H - 1 - y; }
    lv_point_t p = { x, y };
    if (hud_hit(x, y) || lv_indev_search_obj(lv_layer_sys(), &p) || lv_indev_search_obj(lv_layer_top(), &p))
        return false;
    /* During a slide the screen contains two noninteractive pictures.
     * Hit-test the destination at its own origin before settling it.
     * A tap can finish the transition, never select a still-moving row. */
    lv_obj_t *target = sliding_page();
    if (target)
    {
        if (target != pages[npages - 1] || (mini && lv_indev_search_obj(mini, &p))) return false;
        lv_area_t area;
        lv_obj_get_coords(target, &area);
        p.x += area.x1;
    }
    lv_obj_t *hit = lv_indev_search_obj(target ? target : lv_screen_active(), &p);
    /* Header drags use the same contact origin as the body. Keep the
     * status bar, popups and controls on their own input paths. */
    bool header = !target && npages > 1 && lv_obj_has_flag(pages[npages - 1], LV_OBJ_FLAG_USER_2) &&
                  y >= SB_H && y < SB_H + SL_HDR_H;
    for (lv_obj_t *o = hit; o; o = lv_obj_get_parent(o))
    {
        if (o == mini || lv_obj_has_flag(o, LV_OBJ_FLAG_USER_1) ||
            lv_obj_check_type(o, &lv_slider_class) || lv_obj_check_type(o, &lv_canvas_class)) return false;
        if (!lv_obj_has_flag(o, LV_OBJ_FLAG_SCROLLABLE)) continue;
        if (lv_obj_get_parent(o) != pages[npages - 1] || lv_obj_get_scroll_dir(o) != LV_DIR_VER ||
            lv_obj_get_scroll_snap_y(o) != LV_SCROLL_SNAP_NONE) return false;
        /* A contact that catches a glide or its spring-back can continue
         * scrolling, but cannot also activate the row. */
        lv_point_t end;
        lv_obj_get_scroll_end(o, &end);
        int top = lv_obj_get_scroll_y(o);
        finger.brake = target || lv_indev_get_scroll_obj(touch) == o ||
                       (end.y != top && (top < 0 || lv_obj_get_scroll_bottom(o) < 0));
        /* The next LVGL press stops the old animation. Remember its speed
         * only for a possible follow-up flick on this very list. */
        if (lv_indev_get_scroll_obj(touch) == o)
            finger.incoming = lv_indev_get_scroll_velocity_y(touch);
        if (target)
        {
            ps_end();
            lv_obj_update_layout(target);
        }
        return true;
    }
    finger.header = header;
    return false;
}

static void touch_path_point(int x, int y, uint32_t ms)
{
    if (!finger.down)
    {
        finger.down = true;
        finger.brake = finger.header = false;
        finger.press = ms;
        finger.incoming = 0;
        finger.list = g_state == G_IDLE && touch_on_list(x, y);
        finger.moved = false;
        finger.x0 = x; finger.y0 = y;
        finger.count = finger.reports = 0;
        finger.ahead = 0;
    }
    finger.points[0] = finger.points[1];
    finger.points[1] = finger.points[2];
    finger.points[2] = (struct touch_point){x, y, ms};
    finger.reports++;
    int dx = x - finger.x0, dy = y - finger.y0;
    if (finger.list ? dx * dx + dy * dy >= 10 * 10 : abs(dx) > 12 || abs(dy) > 12)
        finger.moved = true;
    if (finger.list && (!finger.count || y != finger.y))
    {
        int stroke = 0;
        if (finger.count)
        {
            struct touch_sample prior = finger.speed[(finger.count - 1) % ARRAYLEN(finger.speed)];
            stroke = y - prior.y;
            if (stroke * prior.stroke > 0 && ms - prior.ms <= 120) stroke += prior.stroke;
        }
        finger.speed[finger.count++ % ARRAYLEN(finger.speed)] = (struct touch_sample){ y, stroke, ms };
    }
    finger.x = x; finger.y = y;
}

/* Use panel time, including the lift, even if the OS delivered a burst of
 * samples together. A pause damps the throw. A reversal near the end of
 * a swipe should not keep throwing the list in the old direction. */
static int touch_velocity_y(void)
{
    if (finger.count < 2) return 0;
    unsigned n = ARRAYLEN(finger.speed);
    struct touch_sample end = finger.speed[(finger.count - 1) % n], start = end;
    uint32_t held = finger.lift - end.ms;
    if (held >= 80) return 0;
    for (unsigned i = 2; i <= finger.count && i <= n; i++)
    {
        struct touch_sample p = finger.speed[(finger.count - i) % n];
        if (end.ms - p.ms > 120) break;
        int recent = end.y - start.y, earlier = start.y - p.y;
        if (recent * earlier < 0 && abs(earlier) >= 4)
        {
            /* The last point can roll back as the thumb leaves the glass.
             * Trust a substantial turn, or one sustained across samples.
             * For a brief hook measure up to the turn instead. */
            if (abs(recent) >= 20) break;
            if (end.ms - start.ms >= 32)
            {
                if (abs(recent) < 10) return 0; /* settled, with a little drift */
                break;
            }
            /* Don't mistake a wobble at touch-down for the main stroke.
             * Only discard a small return after distinctly longer travel. */
            if (abs(start.stroke) < 2 * abs(recent) + 8) break;
            end = start;
        }
        start = p;
        if (end.ms - start.ms >= 56) break;
    }
    int dt = (int)(end.ms - start.ms);
    if (!dt) return 0;
    int v = (end.y - start.y) * 1000 / LV_MAX(dt, 8);
    if (held > 30) v = v * (80 - (int)held) / 50;
    if (abs(v) < 100) return 0;
    /* Preserve ordinary flicks. Above that, compress very short, fast
     * samples smoothly instead of making every fast swipe identical. */
    int speed = abs(v);
    if (speed > 4800)
    {
        int extra = speed - 4800;
        speed = 4800 + 2400 * extra / (2400 + extra);
    }
    if (sl_flipped) v = -v;
    v = v < 0 ? -speed : speed;

    /* Keep one-to-one tracking under the finger. Only a brisk flick in
     * the same direction adds momentum at lift. Ease in the gain so a
     * short correction or a slow drag can still bring the list to rest. */
    int old = finger.incoming, dy = sl_flipped ? finger.y0 - end.y : end.y - finger.y0;
    uint32_t duration = finger.lift - finger.press;
    if (old * v > 0 && dy * v > 0 && duration < 240 && held < 50)
    {
        int prior = abs(old);
        int gain = LV_MIN(100, 240 - (int)duration);
        gain = LV_MIN(gain, (abs(dy) - 32) * 2);
        gain = LV_MIN(gain, (speed - 500) / 6);
        gain = LV_MIN(gain, (50 - (int)held) * 5);
        if (gain > 0)
        {
            /* Combine the remaining glide with the new impulse. Reduce
             * only the increment as we approach the integrator's limit. */
            /* A short nudge on a very fast list should let the finger
             * take over. Ease out carry above three times its speed. */
            if (prior > 3 * speed)
            {
                int excess = prior - 3 * speed;
                prior = 3 * speed + excess * speed / (excess + speed);
            }
            int base = LV_MAX(speed, prior), impulse = LV_MIN(speed, prior);
            int room = LV_INDEV_MAX_VELOCITY_Y - base;
            int target = base + impulse * room / (room + impulse);
            speed += (target - speed) * gain / 100;
            v = v < 0 ? -speed : speed;
        }
    }
    return v;
}

/* The button thread already sampled a move. A repeat only wakes the
 * button queue every 40 ms, so check for new samples on the passes the
 * UI is making anyway. Never wake the idle or dark-screen reader here. */
static void touch_motion_ready(void)
{
    if ((finger.list || finger.header || g_state == G_BACK || (!finger.down && lv_indev_get_scroll_obj(touch))) && !wallpaper_screen_dark &&
        tap_trail_at != button_touch_trail_end())
        lv_timer_ready(lv_indev_get_read_timer(touch));
}

/* If the first read bundled several samples, the panel's start and the
 * first dispatched point differ. Measure speed on one clock and path. */
static int touch_back_velocity(void)
{
    uint32_t dt = finger.lift - finger.press;
    int dx = sl_flipped ? finger.x0 - finger.x : finger.x - finger.x0;
    return dt && dt <= INT32_MAX ? dx * 1000 / (int)dt : 0;
}

/* The panel scans every 11 ms, so a finger can be on its way that long
 * before the first report. How far it got, going right at this speed. */
static int touch_unseen(void)
{
    uint32_t dt = finger.points[2].ms - finger.press;
    int dx = sl_flipped ? finger.x0 - finger.x : finger.x - finger.x0;
    return finger.reports > 1 && dt && dt <= 100 ? LV_CLAMP(0, dx * 11 / (int)dt, 48) : 0;
}

/* 11 ms between positions on the R1, 23 from the stock driver alone. Fill only a short part of a
 * missing interval, after two consistent strokes on an established drag.
 * Never use this position for hit testing, navigation decisions or speed.
 * A slow finger may stop or turn at any moment, so stay within a few
 * pixels of it. A flick can't: held to those, a list nearly stood still
 * between two reports, then leapt. Follow one all the way. */
#define TOUCH_LEAD_PX 14
#define TOUCH_LEAD_MS 22
#define TOUCH_FLICK_MS 33     /* a finger that has left is silent this long before its lift */
#define TOUCH_FLICK  1000     /* px/s: from here on a list's limit opens, and is gone by 2,000 */
#define TOUCH_SETTLE_MS 60
static int touch_lead(bool horizontal)
{
    if (!finger.down || finger.pending || finger.reports < 3) return 0;
    const struct touch_point *p = finger.points;
    uint32_t age = lv_tick_get() - p[2].ms;
    uint32_t dt = p[2].ms - p[1].ms, prior = p[1].ms - p[0].ms;
    if (!age || age >= TOUCH_SETTLE_MS || dt < 6 || dt > 35 || prior < 6 || prior > 35) return 0;
    int v = horizontal ? p[2].x - p[1].x : p[2].y - p[1].y;
    int w = horizontal ? p[1].x - p[0].x : p[1].y - p[0].y;
    if (abs(v) < 2 || abs(w) < 2 || (v < 0) != (w < 0)) return 0;
    int speed = LV_MIN(abs(v) * 1000 / (int)dt, abs(w) * 1000 / (int)prior);
    /* A slow report (up to 34 ms) plus 15 ms in the queue can still
     * be in transit. Hold the capped estimate, then settle by 60 ms. */
    int over = horizontal ? 0 : LV_MAX(0, speed - TOUCH_FLICK);
    int ms = LV_MIN(over ? TOUCH_FLICK_MS : TOUCH_LEAD_MS, LV_MIN(age, 2 * (TOUCH_SETTLE_MS - age)));
    int px = LV_MIN((speed * ms + 500) / 1000, TOUCH_LEAD_PX + over * ms / 500);
    return (v < 0) != sl_flipped ? -px : px;
}

/* Restore a final real sample even when it arrives with the lift, unless
 * the picture already leads it in the direction of the actual throw. */
static bool touch_continue_ahead(int y)
{
    if (!finger.ahead || !finger.moved || !lv_indev_get_scroll_obj(touch)) return false;
    int v = touch_velocity_y();
    int lead = g_ly + finger.ahead - (sl_flipped ? H - 1 - y : y);
    return v && (v < 0) == (finger.ahead < 0) && (v < 0 ? lead < 0 : lead > 0);
}

/* px/s: a single report on a list gliding slower than this stops it */
#define TOUCH_BRUSH 600

static void touch_read(lv_indev_t *indev, lv_indev_data_t *data)
{
    int x, y;
    bool down;
    int back_vx = INT32_MIN;  /* no timestamped lift */
    if (finger.pending)
    {
        down = finger.pending == PATH_MOVE;
        x = finger.x; y = finger.y;
        finger.pending = down && !finger.down ? PATH_LIFT : PATH_NONE;
        if (!down && g_state == G_BACK) back_vx = touch_back_velocity();
    }
    else
    {
        int pos = 0;
        down = (button_status_wdata(&pos) & BUTTON_TOUCHSCREEN) != 0;
        x = LV_CLAMP(0, pos >> 16, W - 1);
        y = LV_MIN(pos & 0xffff, H - 1);
        if (down) sl_torture_stop("a touch");
        cfm_touch_read(down, x, y);
        if (tap_trail_skip) { tap_trail_skip = false; touch_path_forget(); }

        bool fresh = finger.awaiting_motion, lift = false;
        finger.awaiting_motion = false;
        int tp, td, fx = -1, fy = 0;
        uint32_t ms;
        unsigned end = button_touch_trail_end();
        if (fresh && !down && tap_trail_at == end)
        {
            /* A hardware key cancelled the queued press without a lift. */
            memset(&finger, 0, sizeof finger);
            data->state = LV_INDEV_STATE_RELEASED;
            return;
        }
        while (tap_trail_at != end && (td = button_touch_trail_timed(&tap_trail_at, &tp, &ms)) >= 0)
        {
            if (td)
            {
                if (!finger.down) fresh = true;
                touch_path_point(LV_CLAMP(0, tp >> 16, W - 1), LV_MIN(tp & 0xffff, H - 1), ms);
            }
            else if (finger.down)
            {
                finger.down = false;
                finger.lift = ms;
                /* Never trust release coordinates: the panel may zero them. */
                if (finger.moved) { tap_replay = 0; fx = -1; }
                if (fresh && !finger.moved) { fx = finger.x0; fy = finger.y0; }
                if (g_state == G_BACK)
                {
                    x = finger.x; y = finger.y;
                    back_vx = touch_back_velocity();
                    down = false;
                    lift = true;
                    break;
                }
                if (finger.list || finger.header) { lift = true; break; }
                fresh = false;
            }
        }
        /* The trail may be a scan or two ahead of the driver's position. */
        if (down && finger.down && !lift) { x = finger.x; y = finger.y; }
        if ((finger.list || finger.header) && (fresh || lift) && !nav_contact_blocked && !sl_power_hides_ui())
        {
            /* On the R1 a fast follow-up flick can be just one position
             * and a lift 22–34 ms later. A press kills LVGL's throw. Leave
             * it running until the next report, then dispatch both points
             * together. A stationary second point brakes normally. */
            if (fresh && finger.list && abs(finger.incoming) >= TOUCH_BRUSH && finger.reports == 1 &&
                (lift ? finger.lift : lv_tick_get()) - finger.press < 40)
            {
                tap_replay = 0;
                finger.awaiting_motion = !lift;
                if (lift) finger.list = false;
                data->state = LV_INDEV_STATE_RELEASED;
                return;
            }
            /* A second finger-down can already be queued. Finish this
             * contact before starting another instead of joining the two. */
            down = !lift;
            x = finger.x; y = finger.y;
            tap_replay = 0;
            int dx = x - finger.x0, dy = y - finger.y0;
            bool vertical = finger.list && abs(dy) >= 10 && abs(dy) >= abs(dx);
            /* Replay through touch_dispatch, which owns the exclusions
             * for rows, overlays and other sideways controls. */
            int right = sl_flipped ? -dx : dx;
            bool back = npages > 1 &&
                        right > 12 && back_swipe(sl_flipped ? W - 1 - finger.x0 : finger.x0, right, dy, true, true, touch_unseen());
            if (fresh && lift && (!finger.moved || (finger.incoming && !vertical && !back)))
            {
                /* A diagonal wobble while catching a glide must still
                 * brake. The original press carries the no-click guard.
                 * A complete tap. Release in this same pass, before a
                 * finger that is already down again can join it. */
                x = finger.x0; y = finger.y0;
                down = true;
                finger.pending = PATH_LIFT;
            }
            /* The first read may already contain motion below slop.
             * Keep it, or the offset persists for the rest of the drag. */
            else if (fresh && (vertical || back || (!lift && (dx || dy))))
            {
                x = finger.x0; y = finger.y0;
                down = true;
                finger.pending = PATH_MOVE;
            }
            else if (lift && back && g_state == G_UNDECIDED)
            {
                /* Even if the last step is too short to claim Back, the
                 * whole stroke travelled too far to click the row. */
                g_dragged = true;
                down = true;
                finger.pending = PATH_LIFT;
            }
            else if (lift && !fresh && (vertical || lv_indev_get_scroll_obj(indev)) &&
                     (g_state == G_UNDECIDED || g_state == G_LVGL) &&
                     (sl_flipped ? H - 1 - y : y) != g_ly + finger.ahead &&
                     !touch_continue_ahead(y))
            {
                down = true;
                finger.pending = PATH_LIFT;
            }
            else if (finger.moved && g_state == G_UNDECIDED)
                g_dragged = true;   /* even if the path came right back to its origin */
        }
        if (fx >= 0 && !down && g_state == G_IDLE && !tap_replay)
        {
            tap_x = fx; tap_y = fy; tap_replay = 1;
        }
        if (tap_replay == 1)
        {
            if (down) tap_replay = 0;
            else { down = true; x = tap_x; y = tap_y; tap_replay = 2; }
        }
        else if (tap_replay == 2) tap_replay = 0;
        if (!down && finger.down)
        {
            /* A hardware button can interrupt the contact without a lift
             * in the trail. Cancel it, leaving the next press independent. */
            if (finger.list && g_state == G_UNDECIDED) g_dragged = true;
            finger.down = false;
            finger.count = 0;
        }
    }
    if (!down && finger.list)
    {
        if (lv_indev_get_scroll_dir(indev) == LV_DIR_VER)
        {
            data->use_velocity_y = true;
            /* A small correction while catching a moving list may track
             * the finger, but it must not launch another glide. */
            data->velocity_y = finger.moved ? touch_velocity_y() : 0;
            /* The list has stood still since the last read. Let the glide
             * make that up, two refreshes at most, in the very next picture. */
            if (data->velocity_y)
            {
                data->velocity_lead = LV_CLAMP(0, (int32_t)(lv_tick_get() - finger.shown), 34);
                lv_timer_ready(lv_display_get_refr_timer(disp));
            }
        }
        finger.list = false;
    }
    if (down && finger.count)
    {
        /* Samples that came with the lift have already moved the list by
         * their own time. Differences only: the panel's clock may be another. */
        uint32_t ms = finger.speed[(finger.count - 1) % ARRAYLEN(finger.speed)].ms;
        finger.shown = finger.pending == PATH_LIFT ? finger.shown + (ms - finger.shown_ms) : lv_tick_get();
        finger.shown_ms = ms;
    }
    if (!down) finger.header = false;
    data->continue_reading = finger.pending != PATH_NONE;
    data->resume_y = finger.list && finger.incoming != 0;
    int previous_y = g_ly + finger.ahead;
    finger.ahead = 0;
    touch_dispatch(indev, data, down, x, y, finger.list && finger.brake, back_vx);
    /* Keep raw data in the recognizers. Only move an already scrolling
     * list, with enough room to reach the real position at either edge. */
    if (finger.list && finger.moved && g_state == G_LVGL && data->state == LV_INDEV_STATE_PRESSED &&
        lv_indev_get_scroll_dir(indev) == LV_DIR_VER)
    {
        int lead = touch_lead(false);
        lv_obj_t *body = lv_indev_get_scroll_obj(indev);
        if (lead && body)
        {
            /* The current scroll offset already includes the last
             * lead. Find the room at the new raw position, then cap
             * the estimate there instead of withdrawing it outright. */
            int step = data->point.y - previous_y;
            int top = lv_obj_get_scroll_top(body), bottom = lv_obj_get_scroll_bottom(body);
            if (top >= 0 && bottom >= 0 && top >= step && bottom >= -step)
            {
                lead = LV_CLAMP(-bottom - step, lead, top - step);
                /* Ran ahead of a finger that is still going? Let it
                 * catch up. Only a silent one draws the list back. */
                if ((step + lead) * lead < 0 && lv_tick_get() - finger.points[2].ms <= TOUCH_FLICK_MS) lead = -step;
                data->point.y = LV_CLAMP(0, data->point.y + lead, H - 1);
                finger.ahead = data->point.y - g_ly;
            }
        }
    }
    /* Snapshot setup can take longer than a report period. Consume a
     * move that arrived during the claim before presenting the edge. */
    if (g_state == G_BACK && finger.down && tap_trail_at != button_touch_trail_end())
        data->continue_reading = true;
    /* The input timer runs before the display timer. If the list moves,
     * let the dirty area reach this frame even just after a redraw. */
    if (finger.list && (finger.moved || data->resume_y) &&
        data->state == LV_INDEV_STATE_PRESSED && data->point.y != previous_y)
        lv_timer_ready(lv_display_get_refr_timer(disp));
}
