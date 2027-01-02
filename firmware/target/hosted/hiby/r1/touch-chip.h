/* HiBy R1 touch positions between driver reports. GPLv2+ */
#ifndef HIBY_R1_TOUCH_CHIP_H
#define HIBY_R1_TOUCH_CHIP_H

#include <stdbool.h>
#include <stdint.h>

/* Report a fallback once, from the UI. Reasons are string literals. */
void r1_touch_chip_fallback(const char *reason);
const char *r1_touch_chip_take_warning(void);
void r1_touch_chip_start(void);
void r1_touch_chip_report(bool down, int64_t us);
/* button-devinput.c accepts each scan once, from either source. */
bool button_touch_trail_chip(int x, int y, uint32_t ms);

#endif
