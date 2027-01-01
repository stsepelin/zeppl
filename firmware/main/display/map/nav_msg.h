#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Navigation from the phone, which does the routing and follows the rider along it.
//
//   ROUTE:    [0x0C][u16 LE len][u8 id][u16 total][u16 offset][u32 x][u32 y] n * [i16 dx][i16 dy]
//   GUIDANCE: [0x0D][u16 LE len][u8 state][u8 maneuver][u8 exit][u8 route_id][u16 passed]
//             [u32 turn_m][u32 left_m][u32 left_s][u16 eta_min][u8 n][n bytes of UTF-8]
//
// A route is the stretch ahead of the rider, as points on the map's own grid:
// tile * 4096 + position in the tile, at MAP_TILE_ZOOM. Chunks come in order.
//
// Mirrored by companion/.../nav/NavCodec.kt. Touch one, touch both.
#define NAV_ROUTE_TYPE    0x0Cu
#define NAV_GUIDANCE_TYPE 0x0Du
#define NAV_ROUTE_MAX     2048
#define NAV_CHUNK_MAX     64  // points in one chunk
#define NAV_STREET_MAX    48

typedef struct {
    int32_t x, y;
} nav_point_t;

typedef struct {
    uint8_t     id;
    uint16_t    total;   // points in the whole route
    uint16_t    offset;  // index of the first point here
    int         n;
    nav_point_t pt[NAV_CHUNK_MAX];
} nav_route_chunk_t;

typedef enum {
    NAV_OFF = 0,
    NAV_ON,
    NAV_REROUTING,
    NAV_ARRIVED,
    NAV_STATE_LAST,
} nav_state_t;

// Wire values; don't reorder.
typedef enum {
    NAV_STRAIGHT = 0,
    NAV_SLIGHT_RIGHT,
    NAV_RIGHT,
    NAV_SHARP_RIGHT,
    NAV_UTURN_RIGHT,
    NAV_UTURN_LEFT,
    NAV_SHARP_LEFT,
    NAV_LEFT,
    NAV_SLIGHT_LEFT,
    NAV_ROUNDABOUT,
    NAV_ARRIVE,
    NAV_MANEUVER_LAST,
} nav_maneuver_t;

typedef struct {
    nav_state_t    state;
    nav_maneuver_t maneuver;
    uint8_t        exit;      // roundabout exit, 0 = unknown
    uint8_t        route_id;  // which route `passed` counts in
    uint16_t       passed;    // points of it already behind the rider
    uint32_t       turn_m;    // to the next maneuver
    uint32_t       left_m, left_s;
    uint16_t       eta_min;  // arrival, minutes since midnight on the phone's clock
    char           street[NAV_STREET_MAX];
} nav_guidance_t;

bool nav_route_parse(const uint8_t *buf, size_t len, nav_route_chunk_t *out);
bool nav_guidance_parse(const uint8_t *buf, size_t len, nav_guidance_t *out);

// "240 m" / "1.2 km", or "700 ft" / "1.2 mi": coarse enough not to flicker.
void nav_format_distance(uint32_t metres, bool miles, char *out, size_t size);
