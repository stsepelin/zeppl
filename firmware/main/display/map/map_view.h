#pragma once
#include <stdbool.h>
#include <stdint.h>

// How the map view moves between position fixes. A phone fixes once a second;
// drawn as they come, the map would jump. This carries the position on from the
// last fix along its course, and fades out the error when the next one lands.

typedef struct {
    double tx, ty;       // tile coordinates at MAP_TILE_ZOOM
    float  heading_deg;  // clockwise from north; < 0 = unknown
    float  speed_mps;
} map_fix_t;

typedef struct {
    map_fix_t fix;
    uint32_t  fix_ms;
    float     turn_dps;      // how fast the course is changing
    double    err_x, err_y;  // where the view was, minus where the fix put it
    float     err_deg;
    bool      placed;
} map_motion_t;

void map_motion_fix(map_motion_t *m, const map_fix_t *fix, uint32_t now_ms);

// Where to draw the rider now. Once known, the heading stays known: a phone stops
// reporting it at a standstill, and the map must not swing north at every light.
void map_motion_at(const map_motion_t *m, uint32_t now_ms, map_fix_t *out);

// Metres across one tile at this latitude.
float map_tile_metres(double ty);

// Scale of the view, 1 = a tile at its cached size: further out the faster you
// ride, and closer in when a turn is near. `turn_m` < 0 = no turn ahead.
// `reach_px` is the distance on screen in which the turn should stay visible.
#define MAP_ZOOM_MIN 0.7f
#define MAP_ZOOM_MAX 1.5f
float map_zoom_target(float speed_mps, float turn_m, float tile_m, float tile_px, float reach_px);

// Move `zoom` towards `target` by one frame of `dt_ms`.
float map_zoom_ease(float zoom, float target, uint32_t dt_ms);
