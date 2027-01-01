#pragma once
#include "nav_msg.h"

// The phone's latest route and guidance. Written by the BLE host task, read by the
// map task.

// Call once before the others. False on OOM: there is then never a route.
bool nav_store_init(void);

// Feed a raw BLE write. True if it was a navigation message, used or not.
bool nav_store_feed(const uint8_t *buf, size_t len);

// The phone is gone: stop guiding.
void nav_store_clear(void);

// The guidance to show now.
void nav_store_guidance(nav_guidance_t *out);

// Copy the route into `pt` (NAV_ROUTE_MAX points) if it is not the one `*generation`
// names. Returns true when it copied, with the count in `*n` and the id in `*id`.
bool nav_store_route(nav_point_t *pt, int *n, uint8_t *id, uint32_t *generation);
