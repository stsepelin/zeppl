#include "nav_msg.h"

#include <stdio.h>
#include <string.h>

#define ROUTE_HEADER    16u
#define GUIDANCE_HEADER 24u

static uint16_t rd_u16(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

static uint32_t rd_u32(const uint8_t *p)
{
    return (uint32_t)rd_u16(p) | (uint32_t)rd_u16(p + 2) << 16;
}

static bool framed(const uint8_t *buf, size_t len, uint8_t type, size_t min)
{
    return len >= min && buf[0] == type && rd_u16(buf + 1) == len - 3;
}

bool nav_route_parse(const uint8_t *buf, size_t len, nav_route_chunk_t *out)
{
    if (!framed(buf, len, NAV_ROUTE_TYPE, ROUTE_HEADER) || (len - ROUTE_HEADER) % 4 != 0)
        return false;
    size_t n = 1 + (len - ROUTE_HEADER) / 4;
    *out     = (nav_route_chunk_t){
        .id = buf[3], .total = rd_u16(buf + 4), .offset = rd_u16(buf + 6), .n = (int)n};
    if (n > NAV_CHUNK_MAX || out->total > NAV_ROUTE_MAX || out->offset + n > out->total)
        return false;
    nav_point_t p = {(int32_t)rd_u32(buf + 8), (int32_t)rd_u32(buf + 12)};
    out->pt[0]    = p;
    for (size_t i = 1; i < n; i++) {
        const uint8_t *d = buf + ROUTE_HEADER + (i - 1) * 4;
        // Unsigned, so a route that wraps past the edge of the map is not undefined.
        p.x        = (int32_t)((uint32_t)p.x + (uint32_t)(int16_t)rd_u16(d));
        p.y        = (int32_t)((uint32_t)p.y + (uint32_t)(int16_t)rd_u16(d + 2));
        out->pt[i] = p;
    }
    return true;
}

bool nav_guidance_parse(const uint8_t *buf, size_t len, nav_guidance_t *out)
{
    if (!framed(buf, len, NAV_GUIDANCE_TYPE, GUIDANCE_HEADER))
        return false;
    uint8_t n = buf[23];
    if (len != GUIDANCE_HEADER + n || n >= NAV_STREET_MAX || buf[3] >= NAV_STATE_LAST)
        return false;
    *out = (nav_guidance_t){
        .state    = (nav_state_t)buf[3],
        .maneuver = buf[4] < NAV_MANEUVER_LAST ? (nav_maneuver_t)buf[4] : NAV_STRAIGHT,
        .exit     = buf[5],
        .route_id = buf[6],
        .passed   = rd_u16(buf + 7),
        .turn_m   = rd_u32(buf + 9),
        .left_m   = rd_u32(buf + 13),
        .left_s   = rd_u32(buf + 17),
        .eta_min  = rd_u16(buf + 21),
    };
    memcpy(out->street, buf + GUIDANCE_HEADER, n);
    return true;
}

static uint32_t round_to(uint32_t v, uint32_t step)
{
    return (v + step / 2) / step * step;
}

void nav_format_distance(uint32_t metres, bool miles, char *out, size_t size)
{
    uint32_t    small  = miles ? (uint32_t)((uint64_t)metres * 3281u / 1000u) : metres;
    uint32_t    tenths = miles ? (uint32_t)((uint64_t)metres * 10u / 1609u) : metres / 100u;
    const char *unit   = miles ? "mi" : "km";
    small              = round_to(small, small < 250 ? 10 : 50);
    if (small < 1000)
        snprintf(out, size, "%u %s", (unsigned)small, miles ? "ft" : "m");
    else if (tenths < 100)
        snprintf(out, size, "%u.%u %s", (unsigned)(tenths / 10), (unsigned)(tenths % 10), unit);
    else
        snprintf(out, size, "%u %s", (unsigned)(tenths / 10), unit);
}
