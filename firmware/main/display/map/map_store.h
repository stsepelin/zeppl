#pragma once
#include "map_tile.h"
#include "map_tile_msg.h"

// The tiles received from the phone, held in PSRAM around the rider. Written by
// the BLE host task, read by the map task.
typedef struct map_store map_store_t;

map_store_t *map_store_create(void);  // NULL on OOM

// Feed one received chunk. Chunks of a tile arrive in order; a gap drops that tile
// and it gets asked for again. True when this chunk completed a tile.
bool map_store_feed(map_store_t *s, const map_tile_chunk_t *c);

// Where the rider is: when the store is full, the tile furthest from here goes.
void map_store_set_center(map_store_t *s, uint32_t tx, uint32_t ty);

bool map_store_has(map_store_t *s, uint32_t tx, uint32_t ty);

// Parse a stored tile into `out`, which then owns its bytes (map_tile_free).
bool map_store_get(map_store_t *s, uint32_t tx, uint32_t ty, map_tile_t *out);

// Counts completed tiles, so a still view knows when to redraw.
uint32_t map_store_generation(map_store_t *s);
