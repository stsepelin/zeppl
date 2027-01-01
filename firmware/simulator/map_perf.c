// Headless map benchmark: replays a recorded route through the production map
// path and prints per-frame timings plus a hash of every pixel produced. Run it
// before and after a change: timings should move, hashes must not.
//
//   map_perf <archive.zmta> <track.txt>      (see README.md for the fixtures)
//
// Host timings are relative only. The P4 is PSRAM-bound, so its ratio will
// differ from the desktop's.

#include "lvgl.h"
#include "map_render.h"
#include "map_source.h"
#include "map_tile.h"
#include "map_view.h"
#include "screen_map.h"
#include "settings.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define TILE_PX    340  // screen_map.c's cache tile size (= the on-device ppt)
#define MAP_W      800
#define MAP_H      452
#define PTS_MAX    1024
#define STEP       0.08   // route points per frame, as in the simulator
#define FRAMES_MAX 12800  // PTS_MAX / STEP

static map_painter_t *s_painter;
static double         s_lat[PTS_MAX], s_lon[PTS_MAX];
static int      s_npts;
static uint32_t s_ns[FRAMES_MAX];

static uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

static uint64_t hash_px(uint64_t h, const uint16_t *px, size_t n)
{
    for (size_t i = 0; i < n; i++)
        h = (h ^ px[i]) * 1099511628211ull;
    return h;
}

static int cmp_u32(const void *a, const void *b)
{
    uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;
    return (x > y) - (x < y);
}

static void report(const char *name, int n, uint64_t hash)
{
    if (n <= 0)
        return;
    uint64_t sum = 0;
    for (int i = 0; i < n; i++)
        sum += s_ns[i];
    qsort(s_ns, (size_t)n, sizeof(s_ns[0]), cmp_u32);
    printf("%-11s n=%-5d total=%8.2fms mean=%7.1fus p50=%7.1fus p99=%7.1fus max=%7.1fus "
           "hash=%016llx\n",
           name, n, sum / 1e6, sum / 1e3 / n, s_ns[n / 2] / 1e3, s_ns[n * 99 / 100] / 1e3,
           s_ns[n - 1] / 1e3, (unsigned long long)hash);
}

static double bearing(int from, int to)
{
    double p1 = s_lat[from] * M_PI / 180.0, p2 = s_lat[to] * M_PI / 180.0;
    double dl = (s_lon[to] - s_lon[from]) * M_PI / 180.0;
    double b  = atan2(sin(dl) * cos(p2), cos(p1) * sin(p2) - sin(p1) * cos(p2) * cos(dl));
    b         = b * 180.0 / M_PI;
    return b < 0 ? b + 360.0 : b;
}

static void route_at(int frame, int zoom, double *tx, double *ty, double *heading)
{
    double pos = frame * STEP;
    int    i0  = (int)pos;
    double f   = pos - i0;
    map_lonlat_to_tilef(s_lon[i0] + f * (s_lon[i0 + 1] - s_lon[i0]),
                        s_lat[i0] + f * (s_lat[i0 + 1] - s_lat[i0]), zoom, tx, ty);
    *heading = bearing(i0, (i0 + 6) % s_npts);
}

// Every tile once: the work done when a tile first scrolls into view.
static void bench_tiles(const map_tileset_t *ts)
{
    static uint16_t px[(TILE_PX + 1) * (TILE_PX + 1)];
    uint64_t        hash = 14695981039346656037ull;
    int             n    = ts->ntiles < FRAMES_MAX ? ts->ntiles : FRAMES_MAX;
    for (int i = 0; i < n; i++) {
        uint64_t t0 = now_ns();
        map_render_tile_data(s_painter, px, TILE_PX, &ts->tiles[i]);
        s_ns[i] = (uint32_t)(now_ns() - t0);
        hash    = hash_px(hash, px, (TILE_PX + 1) * (TILE_PX + 1));
    }
    report("tile", n, hash);
}

// Whole-view re-raster every frame: the pre-tile-cache design, kept as the
// reference for how much the cache itself buys.
static void bench_uncached(const map_tileset_t *ts, int frames)
{
    static uint16_t px[MAP_W * MAP_H];
    uint64_t        hash = 14695981039346656037ull;
    int             n    = 0;
    for (int i = 0; i < frames; i += 10) {
        double tx, ty, heading;
        route_at(i, ts->zoom, &tx, &ty, &heading);
        uint64_t t0 = now_ns();
        map_render_rgb565(s_painter, px, MAP_W, MAP_H, ts, tx, ty, TILE_PX);
        s_ns[n++] = (uint32_t)(now_ns() - t0);
        hash      = hash_px(hash, px, MAP_W * MAP_H);
    }
    report("uncached", n, hash);
}

static void bench_route(const char *name, lv_obj_t *screen, int zoom, int frames, bool heading_up,
                        double map_zoom)
{
    vehicle_data_t vd = {.gear = GEAR_3, .speed_mph = 45, .rpm = 4000, .engine_temp_c = 85};
    settings_t     settings;
    settings_default(&settings);
    lv_obj_t *canvas = lv_obj_get_child(screen, 0);
    uint64_t  hash   = 14695981039346656037ull;
    int       n      = 0;
    for (int i = 0; i < frames; i++) {
        double tx, ty, heading;
        route_at(i, zoom, &tx, &ty, &heading);
        uint64_t t0    = now_ns();
        bool     drawn = screen_map_render(&(map_view_t){
            .tx = tx, .ty = ty, .heading_deg = heading_up ? heading : -1.0, .zoom = map_zoom});
        uint64_t dt    = now_ns() - t0;
        if (!drawn)
            continue;
        s_ns[n++] = (uint32_t)dt;
        screen_map_commit(&vd, &settings);
        const lv_draw_buf_t *buf = lv_canvas_get_draw_buf(canvas);
        hash                     = hash_px(hash, (const uint16_t *)buf->data, MAP_W * MAP_H);
    }
    report(name, n, hash);
}

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "usage: %s <archive.zmta> <track.txt>\n", argv[0]);
        return 2;
    }
    map_tileset_t *ts = map_tileset_load_file(argv[1]);
    FILE          *tf = fopen(argv[2], "r");
    if (!ts || ts->ntiles == 0 || !tf) {
        fprintf(stderr, "map_perf: cannot load fixtures\n");
        return 1;
    }
    float mph;
    while (s_npts < PTS_MAX && fscanf(tf, "%lf %lf %f", &s_lat[s_npts], &s_lon[s_npts], &mph) == 3)
        s_npts++;
    fclose(tf);
    if (s_npts < 7) {
        fprintf(stderr, "map_perf: track too short\n");
        return 1;
    }
    int frames = (int)((s_npts - 1) / STEP);

    s_painter = map_painter_create();
    lv_init();
    lv_display_create(800, 800);
    map_source_t *src    = map_source_from_tileset(ts, true);
    lv_obj_t     *screen = screen_map_create(src, 800, 800);

    // heading-up first: it is the riding default, and it starts on a cold cache.
    bench_route("heading-up", screen, ts->zoom, frames, true, 1.0);
    bench_route("zoomed-out", screen, ts->zoom, frames, true, MAP_ZOOM_MIN);
    bench_route("north-up", screen, ts->zoom, frames, false, 1.0);
    bench_tiles(ts);
    bench_uncached(ts, frames);
    return 0;
}
