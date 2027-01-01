#include "map_store.h"

#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

#include <stdlib.h>
#include <string.h>

#define SLOTS 256  // the 169 tiles map_tile_request_plan reaches, plus those just passed

typedef struct {
    map_tile_id_t id;
    uint8_t      *buf;  // NULL = free slot
    uint32_t      len;
} slot_t;

struct map_store {
    SemaphoreHandle_t mutex;
    slot_t            slots[SLOTS];
    map_tile_id_t     center;
    uint32_t          generation;

    // Tile being received.
    map_tile_id_t rx_id;
    uint32_t      rx_next;  // next expected offset
    uint8_t       rx[MAP_TILE_MAX_BYTES];
};

map_store_t *map_store_create(void)
{
    map_store_t *s = heap_caps_malloc(sizeof(*s), MALLOC_CAP_SPIRAM);
    if (!s)
        return NULL;
    memset(s, 0, sizeof(*s));
    s->mutex = xSemaphoreCreateMutex();
    if (!s->mutex) {
        free(s);
        return NULL;
    }
    return s;
}

static bool same(map_tile_id_t a, map_tile_id_t b)
{
    return a.tx == b.tx && a.ty == b.ty;
}

static slot_t *find(map_store_t *s, map_tile_id_t id)
{
    for (int i = 0; i < SLOTS; i++)
        if (s->slots[i].buf && same(s->slots[i].id, id))
            return &s->slots[i];
    return NULL;
}

static uint32_t distance(map_tile_id_t a, map_tile_id_t b)
{
    uint32_t dx = a.tx > b.tx ? a.tx - b.tx : b.tx - a.tx;
    uint32_t dy = a.ty > b.ty ? a.ty - b.ty : b.ty - a.ty;
    return dx > dy ? dx : dy;
}

static slot_t *slot_for(map_store_t *s, map_tile_id_t id)
{
    slot_t *slot = find(s, id);
    if (slot)
        return slot;
    slot = &s->slots[0];
    for (int i = 0; i < SLOTS; i++) {
        if (!s->slots[i].buf)
            return &s->slots[i];
        if (distance(s->slots[i].id, s->center) > distance(slot->id, s->center))
            slot = &s->slots[i];
    }
    return slot;
}

static bool commit(map_store_t *s)
{
    uint8_t *buf = heap_caps_malloc(s->rx_next, MALLOC_CAP_SPIRAM);
    if (!buf)
        return false;
    memcpy(buf, s->rx, s->rx_next);
    slot_t *slot = slot_for(s, s->rx_id);
    free(slot->buf);
    *slot = (slot_t){s->rx_id, buf, s->rx_next};
    s->generation++;
    return true;
}

bool map_store_feed(map_store_t *s, const map_tile_chunk_t *c)
{
    bool done = false;
    xSemaphoreTake(s->mutex, portMAX_DELAY);
    if (c->offset == 0) {
        s->rx_id   = c->id;
        s->rx_next = 0;
    }
    if (same(c->id, s->rx_id) && c->offset == s->rx_next) {
        memcpy(s->rx + c->offset, c->data, c->len);
        s->rx_next += c->len;
        if (s->rx_next == c->total)
            done = commit(s);
    }
    xSemaphoreGive(s->mutex);
    return done;
}

void map_store_set_center(map_store_t *s, uint32_t tx, uint32_t ty)
{
    xSemaphoreTake(s->mutex, portMAX_DELAY);
    s->center = (map_tile_id_t){tx, ty};
    xSemaphoreGive(s->mutex);
}

bool map_store_has(map_store_t *s, uint32_t tx, uint32_t ty)
{
    xSemaphoreTake(s->mutex, portMAX_DELAY);
    bool found = find(s, (map_tile_id_t){tx, ty}) != NULL;
    xSemaphoreGive(s->mutex);
    return found;
}

bool map_store_get(map_store_t *s, uint32_t tx, uint32_t ty, map_tile_t *out)
{
    xSemaphoreTake(s->mutex, portMAX_DELAY);
    const slot_t *slot = find(s, (map_tile_id_t){tx, ty});
    bool          ok   = slot && map_tile_parse(slot->buf, slot->len, out);
    xSemaphoreGive(s->mutex);
    return ok;
}

uint32_t map_store_generation(map_store_t *s)
{
    xSemaphoreTake(s->mutex, portMAX_DELAY);
    uint32_t g = s->generation;
    xSemaphoreGive(s->mutex);
    return g;
}
