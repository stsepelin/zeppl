#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Map tiles over the phone link. The cluster asks for the tiles it is missing and
// the phone answers with ZMT0 tiles cut into chunks that fit one BLE write, so a
// reboot, a dropped link or an evicted tile heals on the next request.
//
//   cluster -> phone: [0x43][u16 LE len][u8 zoom][u8 n] n * [u32 tx][u32 ty]
//   phone -> cluster: [0x0B][u16 LE len][u8 zoom][u32 tx][u32 ty][u16 total][u16 offset][data]
//
// Mirrored by companion/.../map/MapTileCodec.kt. Touch one, touch both.
#define MAP_TILE_CHUNK_TYPE   0x0Bu
#define MAP_TILE_REQUEST_TYPE 0x43u
#define MAP_TILE_ZOOM         16
#define MAP_TILE_MAX_BYTES    32768u
#define MAP_TILE_REQUEST_MAX  16
#define MAP_TILE_REQUEST_LEN  (3u + 2u + MAP_TILE_REQUEST_MAX * 8u)

typedef struct {
    uint32_t tx, ty;
} map_tile_id_t;

typedef struct {
    map_tile_id_t  id;
    uint16_t       total;   // bytes in the whole tile
    uint16_t       offset;  // where `data` goes in it
    uint16_t       len;
    const uint8_t *data;  // points into the parsed buffer
} map_tile_chunk_t;

// False if `buf` is not a well-formed chunk of a MAP_TILE_ZOOM tile.
bool map_tile_chunk_parse(const uint8_t *buf, size_t len, map_tile_chunk_t *out);

// Encode a request for up to MAP_TILE_REQUEST_MAX tiles. Returns the frame length,
// 0 if `n` is out of range. `out` must hold MAP_TILE_REQUEST_LEN bytes.
size_t map_tile_request_encode(const map_tile_id_t *ids, int n, uint8_t *out);

// The tile under the point requests are planned around: a little ahead of the rider,
// or under them if `heading_deg` < 0 (unknown).
map_tile_id_t map_tile_request_center(double cx, double cy, double heading_deg);

// Whether a request planned around `center` would consider `id`.
bool map_tile_in_reach(map_tile_id_t center, map_tile_id_t id);

// Pick the missing tiles to ask for, nearest first, around a point a little ahead
// of the rider. `heading_deg` < 0 = unknown. Returns how many were written to
// `out` (at most MAP_TILE_REQUEST_MAX); 0 = everything in reach is here.
typedef bool (*map_tile_have_fn)(void *ctx, map_tile_id_t id);
int map_tile_request_plan(double cx, double cy, double heading_deg, map_tile_have_fn have,
                          void *ctx, map_tile_id_t *out);
