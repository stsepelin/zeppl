#include "map_phone.h"
#include "ble_peripheral.h"
#include "map_store.h"
#include "map_tile_msg.h"
#include "nav_store.h"

#include "esp_log.h"
#include "esp_timer.h"

#include <stdatomic.h>

static const char *TAG = "map_phone";

#define POLL_MS  100
#define STALL_MS 3000  // nothing received for this long: ask for other tiles

// Tiles the phone didn't send are left out for a while, so that those it can't get
// don't keep the cluster from asking for the ones it has. Four requests' worth.
#define SKIP_MAX (4 * MAP_TILE_REQUEST_MAX)
#define SKIP_MS  (4 * STALL_MS)

static map_store_t  *s_store;
static map_source_t *s_src;

static map_tile_id_t s_asked[MAP_TILE_REQUEST_MAX];
static int           s_nasked;
static atomic_uint   s_chunks;  // counted on the BLE task, read on the map task
static unsigned      s_chunks_seen;
static int64_t       s_poll_ms, s_progress_ms;

static struct {
    map_tile_id_t id;
    int64_t       until_ms;
} s_skip[SKIP_MAX];
static int s_skip_next;

map_source_t *map_phone_open(void)
{
    if (!s_store)
        s_store = map_store_create();
    if (!nav_store_init())
        ESP_LOGE(TAG, "no memory for navigation");
    if (s_store && !s_src)
        s_src = map_source_from_store(s_store);
    return s_src;
}

bool map_phone_feed(const uint8_t *buf, size_t len)
{
    if (nav_store_feed(buf, len))
        return true;
    if (len == 0 || buf[0] != MAP_TILE_CHUNK_TYPE)
        return false;
    map_tile_chunk_t c;
    if (!map_tile_chunk_parse(buf, len, &c))
        ESP_LOGW(TAG, "bad map chunk, %u bytes", (unsigned)len);
    else if (s_store) {
        map_store_feed(s_store, &c);
        atomic_fetch_add(&s_chunks, 1);
    }
    return true;
}

static bool have_or_skip(void *ctx, map_tile_id_t id)
{
    const int64_t now = *(const int64_t *)ctx;
    for (int i = 0; i < SKIP_MAX; i++)
        if (s_skip[i].until_ms > now && s_skip[i].id.tx == id.tx && s_skip[i].id.ty == id.ty)
            return true;
    return map_store_has(s_store, id.tx, id.ty);
}

static bool still_waiting(int64_t now, map_tile_id_t center)
{
    unsigned chunks = atomic_load(&s_chunks);
    if (chunks != s_chunks_seen) {
        s_chunks_seen = chunks;
        s_progress_ms = now;
    }
    const bool stalled = now - s_progress_ms > STALL_MS;
    bool       waiting = false;
    for (int i = 0; i < s_nasked; i++) {
        if (map_store_has(s_store, s_asked[i].tx, s_asked[i].ty))
            continue;
        if (stalled) {
            s_skip[s_skip_next].id       = s_asked[i];
            s_skip[s_skip_next].until_ms = now + SKIP_MS;
            s_skip_next                  = (s_skip_next + 1) % SKIP_MAX;
        } else if (map_tile_in_reach(center, s_asked[i])) {
            waiting = true;
        }
    }
    return waiting;
}

void map_phone_request(double cx, double cy, double heading_deg)
{
    int64_t now = esp_timer_get_time() / 1000;
    if (!s_store || now - s_poll_ms < POLL_MS)
        return;
    s_poll_ms                  = now;
    const map_tile_id_t center = map_tile_request_center(cx, cy, heading_deg);
    map_store_set_center(s_store, center.tx, center.ty);
    if (still_waiting(now, center))
        return;

    s_nasked = map_tile_request_plan(cx, cy, heading_deg, have_or_skip, &now, s_asked);
    uint8_t frame[MAP_TILE_REQUEST_LEN];
    size_t  n = map_tile_request_encode(s_asked, s_nasked, frame);
    if (n && !ble_peripheral_notify(frame, (uint16_t)n))
        s_nasked = 0;  // no phone; try again on the next poll
    s_progress_ms = now;
}
