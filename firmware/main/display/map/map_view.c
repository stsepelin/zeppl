#include "map_view.h"
#include "map_tile_msg.h"

#include <math.h>

#define PREDICT_MAX_S 2.5f    // no fix for longer: stop rather than sail on
#define FADE_S        0.5f    // time constant of the correction after a fix
#define JUMP_M        100.0f  // further off than this is not drift: go there at once
#define TURN_MAX_DPS  45.0f
#define TURN_MIN_MPS  2.0f  // slower than this the course is mostly noise
#define TURN_MAX_GAP  3.0f

#define TILES_ACROSS  ((double)(1u << MAP_TILE_ZOOM))
#define EARTH_ROUND_M 40075016.7

static float wrap180(float deg)
{
    deg = fmodf(deg, 360.0f);
    if (deg > 180.0f)
        deg -= 360.0f;
    if (deg < -180.0f)
        deg += 360.0f;
    return deg;
}

static float clampf(float v, float lo, float hi)
{
    return v < lo ? lo : v > hi ? hi : v;
}

float map_tile_metres(double ty)
{
    return (float)(EARTH_ROUND_M / TILES_ACROSS / cosh(M_PI * (1.0 - 2.0 * ty / TILES_ACROSS)));
}

void map_motion_at(const map_motion_t *m, uint32_t now_ms, map_fix_t *out)
{
    *out = m->fix;
    if (!m->placed)
        return;
    float age  = (float)(now_ms - m->fix_ms) / 1000.0f;
    float t    = age < PREDICT_MAX_S ? age : PREDICT_MAX_S;
    float fade = expf(-age / FADE_S);
    if (m->fix.heading_deg >= 0.0f) {
        // The course halfway through is the average one along the arc.
        float a     = (m->fix.heading_deg + m->turn_dps * t / 2.0f) * (float)M_PI / 180.0f;
        float tiles = m->fix.speed_mps * t / map_tile_metres(m->fix.ty);
        out->tx += sinf(a) * tiles;
        out->ty -= cosf(a) * tiles;
        float h          = m->fix.heading_deg + m->turn_dps * t + m->err_deg * fade;
        out->heading_deg = fmodf(h + 720.0f, 360.0f);
    }
    out->tx += m->err_x * fade;
    out->ty += m->err_y * fade;
}

void map_motion_fix(map_motion_t *m, const map_fix_t *fix, uint32_t now_ms)
{
    map_motion_t next = {.fix = *fix, .fix_ms = now_ms, .placed = true};
    if (m->placed) {
        map_fix_t shown;
        map_motion_at(m, now_ms, &shown);
        bool had = m->fix.heading_deg >= 0.0f, has = fix->heading_deg >= 0.0f;
        if (had && has) {
            float gap = (float)(now_ms - m->fix_ms) / 1000.0f;
            if (fix->speed_mps > TURN_MIN_MPS && gap > 0.0f && gap < TURN_MAX_GAP)
                next.turn_dps = clampf(wrap180(fix->heading_deg - m->fix.heading_deg) / gap,
                                       -TURN_MAX_DPS, TURN_MAX_DPS);
            next.err_deg = wrap180(shown.heading_deg - fix->heading_deg);
        } else if (had) {
            next.fix.heading_deg = shown.heading_deg;
            next.fix.speed_mps   = 0.0f;  // no course, so no direction to carry on in
        }
        double dx = shown.tx - fix->tx, dy = shown.ty - fix->ty;
        if (hypot(dx, dy) * map_tile_metres(fix->ty) < JUMP_M) {
            next.err_x = dx;
            next.err_y = dy;
        }
    }
    *m = next;
}

float map_zoom_target(float speed_mps, float turn_m, float tile_m, float tile_px, float reach_px)
{
    // 30 km/h and below: closest. 110 km/h and above: furthest.
    float base = clampf(1.2f - (speed_mps - 8.3f) / (30.5f - 8.3f) * (1.2f - MAP_ZOOM_MIN),
                        MAP_ZOOM_MIN, 1.2f);
    float near = fmaxf(150.0f, speed_mps * 12.0f);
    if (turn_m < 0.0f || turn_m > near)
        return base;
    float fit = reach_px * tile_m / (fmaxf(turn_m, 1.0f) * tile_px);
    return clampf(fit, base, MAP_ZOOM_MAX);
}

float map_zoom_ease(float zoom, float target, uint32_t dt_ms)
{
    return zoom + (target - zoom) * (1.0f - expf(-(float)dt_ms / 700.0f));
}
