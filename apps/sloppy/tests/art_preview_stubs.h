/* Standalone art tests without a running LVGL display. The queue itself
 * is exercised with real jobs and monitored callbacks in art_scaled_test. */
lv_timer_t *lv_timer_create(lv_timer_cb_t cb, uint32_t period, void *u) { (void)cb; (void)period; (void)u; return NULL; }
void lv_timer_pause(lv_timer_t *t) { (void)t; }
void lv_timer_resume(lv_timer_t *t) { (void)t; }
int32_t lv_obj_get_index(const lv_obj_t *o) { (void)o; return 0; }
uint32_t lv_obj_get_child_count(const lv_obj_t *o) { (void)o; return 0; }
void lv_obj_move_to_index(lv_obj_t *o, int32_t i) { (void)o; (void)i; }
bool lv_obj_is_visible(const lv_obj_t *o) { (void)o; return true; }
void lv_timer_set_period(lv_timer_t *t, uint32_t ms) { (void)t; (void)ms; }
uint32_t lv_tick_get(void) { return 0; }
void lv_obj_delete(lv_obj_t *o) { (void)o; }
lv_obj_t *lv_obj_get_parent(const lv_obj_t *o) { (void)o; return NULL; }
