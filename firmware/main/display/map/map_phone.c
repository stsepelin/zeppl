#include "map_phone.h"
#include "ble_peripheral.h"
#include "map_store.h"
#include "map_tile_msg.h"

#include "esp_log.h"
#include "esp_timer.h"

static const char *TAG = "map_phone";

#define POLL_MS  100
#define STALL_MS 3000  // no tile for this long: ask again, nearest first

static map_store_t  *s_store;
static map_source_t *s_src;

static map_tile_id_t s_asked[MAP_TILE_REQUEST_MAX];
static int           s_nasked;
static uint32_t      s_generation;
static int64_t       s_poll_ms, s_progress_ms;

map_source_t *map_phone_open(void)
{
    if (!s_store)
        s_store = map_store_create();
    if (s_store && !s_src)
        s_src = map_source_from_store(s_store);
    return s_src;
}

bool map_phone_feed(const uint8_t *buf, size_t len)
{
    if (len == 0 || buf[0] != MAP_TILE_CHUNK_TYPE)
        return false;
    map_tile_chunk_t c;
    if (!map_tile_chunk_parse(buf, len, &c))
        ESP_LOGW(TAG, "bad map chunk, %u bytes", (unsigned)len);
    else if (s_store)
        map_store_feed(s_store, &c);
    return true;
}

static bool have(void *ctx, map_tile_id_t id)
{
    (void)ctx;
    return map_store_has(s_store, id.tx, id.ty);
}

static bool still_waiting(int64_t now)
{
    uint32_t g = map_store_generation(s_store);
    if (g != s_generation) {
        s_generation  = g;
        s_progress_ms = now;
    }
    if (now - s_progress_ms > STALL_MS)
        return false;
    for (int i = 0; i < s_nasked; i++)
        if (!have(NULL, s_asked[i]))
            return true;
    return false;
}

void map_phone_request(double cx, double cy, double heading_deg)
{
    int64_t now = esp_timer_get_time() / 1000;
    if (!s_store || now - s_poll_ms < POLL_MS)
        return;
    s_poll_ms = now;
    map_store_set_center(s_store, (uint32_t)cx, (uint32_t)cy);
    if (still_waiting(now))
        return;

    s_nasked = map_tile_request_plan(cx, cy, heading_deg, have, NULL, s_asked);
    uint8_t frame[MAP_TILE_REQUEST_LEN];
    size_t  n = map_tile_request_encode(s_asked, s_nasked, frame);
    if (n && !ble_peripheral_notify(frame, (uint16_t)n))
        s_nasked = 0;  // no phone; try again on the next poll
    s_progress_ms = now;
}
