/**
 * @file lv_refr_private.h
 *
 */

#ifndef LV_REFR_PRIVATE_H
#define LV_REFR_PRIVATE_H

#ifdef __cplusplus
extern "C" {
#endif

/*********************
 *      INCLUDES
 *********************/

#include "lv_refr.h"

/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

/* GabagoolOS: one full-width vertical viewport. On a nonuniform
 * background only the opaque rectangles in a nominated grid are reused.
 * The owner supplies height lines of hor_res RGB565 pixels and an array
 * of height content coordinates (-1 when invalid). It must detach the
 * cache before deleting the viewport, freeing or reusing the pixels. */
typedef struct lv_scroll_cache_t {
    lv_obj_t * obj;
    lv_obj_t * grid;
    uint16_t * pixels;
    int32_t * rows;
    int32_t height;
    int32_t x2;     /* The last column held. An index beside the list is neither copied nor damaged by it. */
    lv_draw_buf_t * snapshot; /* Optional screen-aligned page capture. Reads only. */
    void (*clip_cb)(lv_obj_t * obj, lv_area_t * area); /* Exclude stationary, opaque overlays */
} lv_scroll_cache_t;

/**********************
 * GLOBAL PROTOTYPES
 **********************/

void lv_refr_scroll_dirty(lv_scroll_cache_t * cache, const lv_obj_t * obj, const lv_area_t * area);

/**
 * Initialize the screen refresh subsystem
 */
void lv_refr_init(void);

/**
 * Deinitialize the screen refresh subsystem
 */
void lv_refr_deinit(void);

/**
 * Invalidate an area on display to redraw it
 * @param area_p pointer to area which should be invalidated (NULL: delete the invalidated areas)
 * @param disp pointer to display where the area should be invalidated (NULL can be used if there is
 * only one display)
 */
void lv_inv_area(lv_display_t * disp, const lv_area_t * area_p);

/**
 * Get the display which is being refreshed
 * @return the display being refreshed
 */
lv_display_t * lv_refr_get_disp_refreshing(void);

/**
 * Set the display which is being refreshed
 * @param disp the display being refreshed
 */
void lv_refr_set_disp_refreshing(lv_display_t * disp);

/**
 * Called periodically to handle the refreshing
 * @param timer pointer to the timer itself
 */
void lv_display_refr_timer(lv_timer_t * timer);

/**********************
 *      MACROS
 **********************/

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /*LV_REFR_PRIVATE_H*/
