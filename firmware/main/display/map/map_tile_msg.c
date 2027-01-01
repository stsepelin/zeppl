#include "map_tile_msg.h"

#include <math.h>
#include <stdlib.h>

#define CHUNK_HEADER 16  // type + len + zoom + tx + ty + total + offset

// 13x13 tiles, about 4 km across at 59 degrees north: several minutes of riding
// through a dead link, and it fits the store with room for the tiles just passed.
#define REACH 6
#define LEAD  1.5  // tiles ahead of the rider the square is centred on

#define TILES_PER_SIDE (1 << MAP_TILE_ZOOM)

static uint16_t rd16(const uint8_t *p)
{
    return (uint16_t)(p[0] | (p[1] << 8));
}

static uint32_t rd32(const uint8_t *p)
{
    return rd16(p) | ((uint32_t)rd16(p + 2) << 16);
}

static void wr32(uint8_t *p, uint32_t v)
{
    for (int i = 0; i < 4; i++)
        p[i] = (uint8_t)(v >> (8 * i));
}

bool map_tile_chunk_parse(const uint8_t *buf, size_t len, map_tile_chunk_t *out)
{
    if (len <= CHUNK_HEADER || buf[0] != MAP_TILE_CHUNK_TYPE || (size_t)rd16(buf + 1) + 3 != len ||
        buf[3] != MAP_TILE_ZOOM)
        return false;
    *out = (map_tile_chunk_t){
        .id     = {rd32(buf + 4), rd32(buf + 8)},
        .total  = rd16(buf + 12),
        .offset = rd16(buf + 14),
        .len    = (uint16_t)(len - CHUNK_HEADER),
        .data   = buf + CHUNK_HEADER,
    };
    return out->total <= MAP_TILE_MAX_BYTES && (uint32_t)out->offset + out->len <= out->total;
}

size_t map_tile_request_encode(const map_tile_id_t *ids, int n, uint8_t *out)
{
    if (n < 1 || n > MAP_TILE_REQUEST_MAX)
        return 0;
    uint16_t payload = (uint16_t)(2 + n * 8);
    out[0]           = MAP_TILE_REQUEST_TYPE;
    out[1]           = (uint8_t)payload;
    out[2]           = (uint8_t)(payload >> 8);
    out[3]           = MAP_TILE_ZOOM;
    out[4]           = (uint8_t)n;
    for (int i = 0; i < n; i++) {
        wr32(out + 5 + i * 8, ids[i].tx);
        wr32(out + 9 + i * 8, ids[i].ty);
    }
    return 3u + payload;
}

static void look_ahead(double *cx, double *cy, double heading_deg)
{
    if (heading_deg < 0)
        return;
    double a = heading_deg * M_PI / 180.0;
    *cx += LEAD * sin(a);
    *cy -= LEAD * cos(a);
}

map_tile_id_t map_tile_request_center(double cx, double cy, double heading_deg)
{
    look_ahead(&cx, &cy, heading_deg);
    return (map_tile_id_t){(uint32_t)fmax(cx, 0), (uint32_t)fmax(cy, 0)};
}

bool map_tile_in_reach(map_tile_id_t center, map_tile_id_t id)
{
    return abs((int)id.tx - (int)center.tx) <= REACH && abs((int)id.ty - (int)center.ty) <= REACH;
}

int map_tile_request_plan(double cx, double cy, double heading_deg, map_tile_have_fn have,
                          void *ctx, map_tile_id_t *out)
{
    look_ahead(&cx, &cy, heading_deg);
    int    x0 = (int)floor(cx), y0 = (int)floor(cy);
    double dist[MAP_TILE_REQUEST_MAX];
    int    n = 0;
    for (int ty = y0 - REACH; ty <= y0 + REACH; ty++) {
        for (int tx = x0 - REACH; tx <= x0 + REACH; tx++) {
            if (tx < 0 || ty < 0 || tx >= TILES_PER_SIDE || ty >= TILES_PER_SIDE)
                continue;
            double dx = tx + 0.5 - cx, dy = ty + 0.5 - cy, d = dx * dx + dy * dy;
            if (n == MAP_TILE_REQUEST_MAX && d >= dist[n - 1])
                continue;
            map_tile_id_t id = {(uint32_t)tx, (uint32_t)ty};
            if (have(ctx, id))
                continue;
            int i = n < MAP_TILE_REQUEST_MAX ? n++ : n - 1;
            for (; i > 0 && dist[i - 1] > d; i--) {
                dist[i] = dist[i - 1];
                out[i]  = out[i - 1];
            }
            dist[i] = d;
            out[i]  = id;
        }
    }
    return n;
}
