#include "nav_store.h"

#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

#include <string.h>

static SemaphoreHandle_t s_mutex;
static nav_point_t      *s_route, *s_rx;  // the one in use, and the one arriving
static int               s_n, s_rx_n;
static uint8_t           s_id, s_rx_id;
static uint32_t          s_generation;
static nav_guidance_t    s_guidance;

bool nav_store_init(void)
{
    if (s_mutex)
        return true;
    s_route = heap_caps_malloc(NAV_ROUTE_MAX * sizeof(nav_point_t), MALLOC_CAP_SPIRAM);
    s_rx    = heap_caps_malloc(NAV_ROUTE_MAX * sizeof(nav_point_t), MALLOC_CAP_SPIRAM);
    if (s_route && s_rx)
        s_mutex = xSemaphoreCreateMutex();
    return s_mutex != NULL;
}

static void take_chunk(const nav_route_chunk_t *c)
{
    if (c->offset == 0) {
        s_rx_id = c->id;
        s_rx_n  = 0;
    }
    if (c->id != s_rx_id || c->offset != s_rx_n)
        return;  // a gap: the phone sends the route again after a reconnect
    memcpy(s_rx + s_rx_n, c->pt, (size_t)c->n * sizeof(nav_point_t));
    s_rx_n += c->n;
    if (s_rx_n < c->total)
        return;
    nav_point_t *t = s_route;
    s_route        = s_rx;
    s_rx           = t;
    s_n            = s_rx_n;
    s_id           = s_rx_id;
    s_generation++;
}

bool nav_store_feed(const uint8_t *buf, size_t len)
{
    if (len == 0 || (buf[0] != NAV_ROUTE_TYPE && buf[0] != NAV_GUIDANCE_TYPE))
        return false;
    if (!s_mutex)
        return true;
    nav_guidance_t           g;
    static nav_route_chunk_t c;  // 520 bytes, off the BLE host's stack; one writer
    if (buf[0] == NAV_ROUTE_TYPE && nav_route_parse(buf, len, &c)) {
        xSemaphoreTake(s_mutex, portMAX_DELAY);
        take_chunk(&c);
        xSemaphoreGive(s_mutex);
    } else if (nav_guidance_parse(buf, len, &g)) {
        xSemaphoreTake(s_mutex, portMAX_DELAY);
        s_guidance = g;
        xSemaphoreGive(s_mutex);
    }
    return true;
}

void nav_store_clear(void)
{
    if (!s_mutex)
        return;
    xSemaphoreTake(s_mutex, portMAX_DELAY);
    s_guidance = (nav_guidance_t){0};
    xSemaphoreGive(s_mutex);
}

void nav_store_guidance(nav_guidance_t *out)
{
    *out = (nav_guidance_t){0};
    if (!s_mutex)
        return;
    xSemaphoreTake(s_mutex, portMAX_DELAY);
    *out = s_guidance;
    xSemaphoreGive(s_mutex);
}

bool nav_store_route(nav_point_t *pt, int *n, uint8_t *id, uint32_t *generation)
{
    if (!s_mutex)
        return false;
    xSemaphoreTake(s_mutex, portMAX_DELAY);
    bool fresh = *generation != s_generation;
    if (fresh) {
        memcpy(pt, s_route, (size_t)s_n * sizeof(*pt));
        *n          = s_n;
        *id         = s_id;
        *generation = s_generation;
    }
    xSemaphoreGive(s_mutex);
    return fresh;
}
