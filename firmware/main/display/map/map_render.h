#pragma once
#include "map_tile.h"

// Working memory for drawing. Each task that draws needs its own.
typedef struct map_painter map_painter_t;
map_painter_t             *map_painter_create(void);  // NULL on OOM

// Software rasteriser: draw a tileset into a caller-owned RGB565 buffer, centred
// on a fractional tile coordinate. Pure (no LVGL); the sim wraps the buffer in
// an lv_canvas, the device will blit it. `ppt` = pixels per tile (zoom of the
// view). Water fills draw first, then roads minor->major so arterials sit on top.
void map_render_rgb565(map_painter_t *painter, uint16_t *buf, int w, int h, const map_tileset_t *ts,
                       double center_tx, double center_ty, double ppt);

// Rasterise a single tile (tx,ty), px pixels to a side, into a (px+1)*(px+1) RGB565
// buffer: the last row and column repeat the next tiles' first, so a renderer can blend
// neighbouring pixels right up to the edge. (Filled with the
// background first; features drawn in the same order, smooth-edged). Used by the tile-bitmap
// cache: each tile is rendered once, then composited by blitting - so scrolling
// the map is a memcpy, not a re-rasterise. Fills only the background if the tile
// isn't in the set (off the edge of the baked area).
void map_render_tile(map_painter_t *painter, uint16_t *dst, int px, const map_tileset_t *ts,
                     uint32_t tx, uint32_t ty);

// Draw over an already rendered buffer: a line through the n points in `xy`, `width`
// px wide with round ends (one point gives a disc), and a filled polygon.
void map_render_line(map_painter_t *painter, uint16_t *buf, int w, int h, const float *xy, int n,
                     uint16_t color, float width);
void map_render_polygon(map_painter_t *painter, uint16_t *buf, int w, int h, const float *xs,
                        const float *ys, int n, uint16_t color);

// Rasterise an already-parsed tile (or just the background if `tile` is NULL).
// The streaming SD path reads+parses a tile on demand and rasterises it here,
// without the tileset holding every tile's geometry in RAM.
void map_render_tile_data(map_painter_t *painter, uint16_t *dst, int px, const map_tile_t *tile);
