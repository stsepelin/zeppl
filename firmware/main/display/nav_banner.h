#pragma once
#include "lvgl.h"
#include "nav_msg.h"
#include "units.h"

// Turn-by-turn overlay on the map: the next turn at the top, and time, distance
// and arrival along the bottom edge of the map. Hidden until guidance is on.

#define NAV_BANNER_H 154  // rows at the top it hides while shown

// `map_h` = height of the map area, which starts at the top of `scr`.
void nav_banner_create(lv_obj_t *scr, int map_h);

// Cached; call UNDER the LVGL lock.
void nav_banner_update(const nav_guidance_t *g, display_units_t units);
