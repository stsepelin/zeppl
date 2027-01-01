#include "map_sd.h"
#include "ble_peripheral.h"
#include "gps_source.h"
#include "map_phone.h"
#include "map_source.h"
#include "map_tile.h"
#include "map_view.h"
#include "nav_banner.h"
#include "nav_store.h"
#include "phone_data.h"
#include "screen_map.h"
#include "settings_store.h"
#include "ui_manager.h"
#include "vehicle_data.h"

#include "bsp/esp-bsp.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lvgl.h"
#include "sd_mount.h"

static const char *TAG = "map_sd";

// On screen, how far ahead of the rider the next turn should be while approaching it.
#define TURN_REACH_PX 170.0f  // clear of the turn banner
#define TILE_PX       340.0f  // screen_map.c's cached tile

#define MAP_SD_FRAME_MS     33  // ~30 fps: the fixed-point rotate + PPA leave headroom, and
#define LOC_STALE_MS        5000
#define GPS_MODULE_STALE_MS 3000  // module fix older than this -> fall back to the phone

#if !CONFIG_VROD_MAP_PHONE && !CONFIG_VROD_MAP_SD_CELLS
static map_tileset_t *s_ts;  // single-archive path only; the cell grid owns its own
#endif
static map_source_t *s_src;
static lv_obj_t     *s_screen;

#if CONFIG_VROD_MAP_PHONE
// Hand the phone's route and guidance to the screen. Returns the metres to the next
// turn, or -1. `g` is left off once the phone has been gone for a while.
#define NAV_LINGER_MS 30000
static float update_navigation(nav_guidance_t *g, uint32_t now_ms)
{
    static nav_point_t *route;
    static int          n;
    static uint8_t      id;
    static uint32_t     generation, linked_ms;

    ble_peripheral_state_t bt;
    ble_peripheral_get_state(&bt);
    if (bt.connected)
        linked_ms = now_ms;
    else if (now_ms - linked_ms > NAV_LINGER_MS)
        nav_store_clear();

    if (!route)
        route = heap_caps_malloc(NAV_ROUTE_MAX * sizeof(*route), MALLOC_CAP_SPIRAM);
    if (route && nav_store_route(route, &n, &id, &generation))
        screen_map_set_route(NULL, 0, 0);  // same buffer, new points
    nav_store_guidance(g);
    bool on = route && g->state == NAV_ON && g->route_id == id;
    screen_map_set_route(route, on ? n : 0, on ? g->passed : 0);
    return g->state == NAV_ON ? (float)g->turn_m : -1.0f;
}
#endif

#if CONFIG_VROD_MAP_PHONE
// Draws new tiles ahead of the map's movement. On core 0, in what LVGL leaves of it.
static void tile_task(void *arg)
{
    (void)arg;
    for (;;)
        if (!screen_map_work())
            vTaskDelay(pdMS_TO_TICKS(10));
}
#endif

static void anim_task(void *arg)
{
    (void)arg;
    uint32_t frame = 0;
    double   cx, cy;
    map_source_center(s_src, &cx, &cy);          // hold here until a fix arrives
    bool placed = !map_source_is_remote(s_src);  // phone tiles: nowhere to be before a fix

    map_motion_t     motion   = {0};
    map_nav_source_t moved_by = MAP_NAV_NONE;  // whose fix `motion` last took, and which
    uint32_t         fix_seq = 0, last_frame_ms = 0;
    float            zoom = 1.0f;

    TickType_t wake = xTaskGetTickCount();
    for (;;) {
        if (lv_screen_active() != s_screen) {
            vTaskDelay(pdMS_TO_TICKS(120));
            wake = xTaskGetTickCount();
            continue;
        }

        vehicle_data_t vd;
        vehicle_data_get(&vd);

        // Dual-source position: prefer the onboard GPS module (fresh, low
        // latency, real course-over-ground); fall back to the phone's GPS over
        // BLE when the module has no recent fix. When no module is compiled in,
        // gps_source stays empty (fix_ok false) and we always use the phone.
        map_fix_t        fix    = {.heading_deg = -1.0f};
        int              level  = map_source_zoom(s_src);
        uint32_t         seq    = 0;
        map_nav_source_t source = MAP_NAV_NONE;  // what's actually driving the view
        gps_source_t     g;
        gps_source_get(&g);
        uint32_t now_ms = (uint32_t)(esp_timer_get_time() / 1000);
        if (g.fix_ok && (now_ms - g.time_ms) < GPS_MODULE_STALE_MS) {
            map_lonlat_to_tilef(g.lon_e7 / 1e7, g.lat_e7 / 1e7, level, &fix.tx, &fix.ty);
            fix.heading_deg = g.heading_deg;
            fix.speed_mps   = g.speed_mph * 0.44704f;
            seq             = g.time_ms;
            source          = MAP_NAV_MODULE;
        } else {
            phone_location_t loc;
            phone_data_get_location(&loc);
            if (loc.valid && loc.age_ms < LOC_STALE_MS) {
                map_lonlat_to_tilef(loc.lon_e7 / 1e7, loc.lat_e7 / 1e7, level, &fix.tx, &fix.ty);
                if (loc.heading_cd != 0xFFFF) {
                    fix.heading_deg = loc.heading_cd / 100.0f;
                    fix.speed_mps   = loc.speed_cms / 100.0f;
                }
                seq    = loc.seq;
                source = MAP_NAV_PHONE;
            }
        }

        if (source != MAP_NAV_NONE && (source != moved_by || seq != fix_seq)) {
            map_motion_fix(&motion, &fix, now_ms);
            moved_by = source;
            fix_seq  = seq;
        }
        nav_guidance_t guidance = {0};
        float          turn_m   = -1.0f;
#if CONFIG_VROD_MAP_PHONE
        turn_m = update_navigation(&guidance, now_ms);
        screen_map_set_covered(guidance.state != NAV_OFF ? NAV_BANNER_H : 0);
#endif
        placed |= motion.placed;
        if (placed) {
            double heading = -1.0;
            if (motion.placed) {
                map_fix_t now;
                map_motion_at(&motion, now_ms, &now);
                cx      = now.tx;
                cy      = now.ty;
                heading = now.heading_deg;
                zoom    = map_zoom_ease(zoom,
                                        map_zoom_target(now.speed_mps, turn_m, map_tile_metres(cy),
                                                        TILE_PX, TURN_REACH_PX),
                                        now_ms - last_frame_ms);
            }
            last_frame_ms = now_ms;
            map_source_set_center(s_src, cx, cy, heading);  // paged sources prefetch here
#if CONFIG_VROD_MAP_PHONE
            map_phone_request(cx, cy, heading);
#endif
            screen_map_render(
                &(map_view_t){.tx = cx, .ty = cy, .heading_deg = heading, .zoom = zoom});
        }
        bsp_display_lock(-1);
        screen_map_commit(&vd, settings_store_current());
        nav_banner_update(&guidance, settings_store_current()->units);
        screen_map_set_no_coverage(!map_source_covers(s_src, (uint32_t)cx, (uint32_t)cy));
        screen_map_set_nav_source(source, g.sats_in_view, g.fix_ok);  // SAT n / BT badge
        ble_peripheral_state_t bt;
        ble_peripheral_get_state(&bt);
        screen_map_set_phone_link(bt.connected);  // blue phone-link dot
        bsp_display_unlock();

        // Map-health telemetry (~every 2 s): if the map blanks mid-ride this tells
        // leak (free_kb falls steadily) from fragmentation (free_kb steady but
        // largest_kb collapses) from SD trouble (read_fails climbs). PSRAM = SPIRAM.
        if (++frame % 60 == 0) {
            ESP_LOGI(TAG, "map heap: free=%uKB largest=%uKB min_ever=%uKB read_fails=%u",
                     (unsigned)(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024),
                     (unsigned)(heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM) / 1024),
                     (unsigned)(heap_caps_get_minimum_free_size(MALLOC_CAP_SPIRAM) / 1024),
                     (unsigned)map_tileset_read_fails());
        }
        if (!xTaskDelayUntil(&wake, pdMS_TO_TICKS(MAP_SD_FRAME_MS))) {
            // Overran the frame: start the next one at once instead of catching up,
            // but still let the idle task in.
            vTaskDelay(1);
            wake = xTaskGetTickCount();
        }
    }
}

void map_sd_load(void)
{
    if (s_src)
        return;  // already loaded (lazy + idempotent)
#if !CONFIG_VROD_MAP_PHONE
    if (sd_mount() != ESP_OK)
        return;
#endif

#if CONFIG_VROD_MAP_PHONE
    s_src = map_phone_open();
    if (!s_src) {
        ESP_LOGE(TAG, "no memory for phone map tiles");
        return;
    }
    ESP_LOGI(TAG, "map tiles from the phone, z%d", map_source_zoom(s_src));
#elif CONFIG_VROD_MAP_SD_CELLS
    // GPS-paged cell grid: read <dir>/world.hdr and keep only the cells near the
    // rider open, so a whole continent lives on the card (map-worldwide-plan.md).
    s_src = map_source_open_cells(CONFIG_VROD_MAP_SD_DIR);
    if (!s_src) {
        ESP_LOGE(TAG, "bad/missing cell map at %s/world.hdr", CONFIG_VROD_MAP_SD_DIR);
        return;
    }
    ESP_LOGI(TAG, "paged cell map z%d from %s", map_source_zoom(s_src), CONFIG_VROD_MAP_SD_DIR);
#else
    // Streaming: read only the tile index into RAM and keep the file open, so a
    // country-sized archive (tens of MB) costs ~index bytes, not the whole file
    // in PSRAM. Tiles are read off the card on demand as the map scrolls.
    s_ts = map_tileset_open_file(CONFIG_VROD_MAP_SD_PATH);
    if (!s_ts || s_ts->ntiles == 0) {
        ESP_LOGE(TAG, "bad/missing archive %s", CONFIG_VROD_MAP_SD_PATH);
        map_tileset_free(s_ts);
        s_ts = NULL;
        return;
    }
    ESP_LOGI(TAG, "streaming %d tiles z%d from %s", s_ts->ntiles, s_ts->zoom,
             CONFIG_VROD_MAP_SD_PATH);
    s_src = map_source_from_tileset(s_ts, true);  // owns the streamed tileset
#endif

    bsp_display_lock(-1);
    s_screen = screen_map_create(s_src, 800, 800);
    ui_manager_set_map_screen(s_screen);
    bsp_display_unlock();

#if CONFIG_VROD_MAP_PHONE
    if (xTaskCreatePinnedToCoreWithCaps(tile_task, "map_tiles", 6144, NULL, 2, NULL, 0,
                                        MALLOC_CAP_SPIRAM) == pdPASS)
        screen_map_set_worker();
#endif
    // Core 1: LVGL outranks this task on core 0 and would preempt it every frame.
    xTaskCreatePinnedToCoreWithCaps(anim_task, "map_sd", 8192, NULL, 4, NULL, 1, MALLOC_CAP_SPIRAM);
}
