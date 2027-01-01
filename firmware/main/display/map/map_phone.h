#pragma once
#include "map_source.h"
#include <stddef.h>

// Map tiles streamed from the phone (CONFIG_VROD_MAP_PHONE): owns the tile store,
// asks the phone for what is missing, and takes in what it sends.

// The source the map screen draws from. Idempotent; NULL on OOM.
map_source_t *map_phone_open(void);

// Feed a raw BLE write. True if it was a map tile chunk, whether or not it was used.
bool map_phone_feed(const uint8_t *buf, size_t len);

// Ask for missing tiles around the rider. Call every frame; it paces itself.
void map_phone_request(double cx, double cy, double heading_deg);
