#include "screen_map.h"
#include "esp_heap_caps.h"

#include "fuel_arc.h"
#include "map_render.h"
#include "map_style.h"
#include "map_view.h"
#include "nav_banner.h"
#include "rpm_bar.h"
#include "sprite_raster.h"
#include "theme.h"
#include "units.h"
#include "warning_lights.h"

#include <math.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

LV_FONT_DECLARE(jbm_bold_90);
LV_FONT_DECLARE(jbm_bold_45);
LV_FONT_DECLARE(jbm_bold_33);
LV_FONT_DECLARE(jbm_bold_26);
LV_FONT_DECLARE(mdi_36);
LV_FONT_DECLARE(mdi_60);

#define ICON_ARROW_L "\xF3\xB0\x9C\xB1"  // U+F0731 arrow-left-bold
#define ICON_ARROW_R "\xF3\xB0\x9C\xB4"  // U+F0734 arrow-right-bold

// Compact cluster on the 800x800 round panel: the map fills the top (corners
// masked by the round bezel); below the chord sit a row of warning lamps, then a
// readout row - TEMP | GEAR | SPEED (big, centre) | RPM | FUEL - and a
// horizontal RPM bar hugging the bottom bezel.
#define SCR_W          800
#define MAP_H          452  // chord y; smaller map, taller info section below
#define MOVE_THRESH_PX 0.5  // skip a map redraw if the view shifted less
// Tile-bitmap cache: each map tile is rasterised once at TILE_PX (= the view's
// px-per-tile), then scrolling is just a blit of the cached tiles into the
// canvas - no per-frame re-rasterise.
#define TILE_PX 340
// Bitmaps have an extra row and column, see map_render_tile_data.
#define TILE_ROW (TILE_PX + 1)
#define BLOCK_PX 8  // a power of two
#define BLOCKS   ((TILE_PX + BLOCK_PX - 1) / BLOCK_PX)
#define AHEAD_PX 90      // on the canvas; over two seconds at 130 km/h
#define NOT_FLAT 0x0001  // no map colour
#define CACHE_N  32      // the 17 a view can touch, and those around them
// The rider sits low in the view when the heading is up, to see further ahead.
#define RIDER_Y_AHEAD  330
#define RIDER_Y_CENTER (MAP_H / 2)
// The tiles are sampled straight into the canvas through the rotation and zoom.
// GRID_N of them, in each direction, cover the furthest corner from the rider
// (~518 px) at MAP_ZOOM_MIN and any heading. Only those the view really touches
// are fetched, 17 at most, so a frame's tiles all stay cached while it draws.
#define GRID_N 6

static lv_obj_t     *s_canvas;
static lv_obj_t     *s_warn;
static lv_obj_t     *s_temp_v;
static lv_obj_t     *s_gear_v;
static lv_obj_t     *s_speed_v;
static lv_obj_t     *s_speed_u;
static lv_obj_t     *s_rpm_bar;
static lv_obj_t     *s_fuel_arc;
static lv_obj_t     *s_turn_l;
static lv_obj_t     *s_turn_r;
static lv_obj_t     *s_no_map;  // "off area" overlay, shown when position has no tiles
static lv_obj_t     *s_sat;     // corner GPS satellite badge (module reception)
static lv_obj_t     *s_bt;      // corner phone-link (BLE) badge
static map_source_t *s_src;

// Double buffer: the map composites into the back buffer OFF the LVGL lock, then
// the commit swaps the canvas to it under the lock.
static uint16_t *s_buf[2];
static int       s_front;       // buffer the canvas currently shows
static int       s_back_ready;  // buffer holding a fresh render, or -1

static bool       s_have_last;
static map_view_t s_last;
static uint32_t   s_last_generation;

static const nav_point_t *s_route;  // borrowed
static int                s_route_n, s_route_passed;
static int16_t            s_edge[MAP_H];  // where each row of the round panel begins
static int                s_covered;      // rows at the top that something opaque hides
static float             *s_route_xy;     // NAV_ROUTE_MAX points on the canvas

typedef struct {
    uint16_t px[TILE_ROW * TILE_ROW];
    uint16_t flat[BLOCKS][BLOCKS];  // the colour of each block, if it has just one
} tile_bitmap_t;

// Tile-bitmap LRU. Each slot holds one rasterised tile; buffers are allocated lazily in
// PSRAM as tiles are first seen.
//
// Rasterising takes longer than a frame may, so where a second task can do it (see
// screen_map_work) a new tile starts out WANTED and shows as background meanwhile, which
// is rarely seen as tiles are wanted ahead of time. A WANTED slot is that task's alone:
// this side neither draws from it nor gives it away.
typedef enum {
    SLOT_EMPTY,
    SLOT_WANTED,
    SLOT_BLANK,  // drawn, but without data: the tile may still arrive
    SLOT_DRAWN,
} slot_state_t;

typedef struct {
    tile_bitmap_t *bitmap;
    uint32_t       tx, ty, lru;
    _Atomic int    state;
} slot_t;

static slot_t         s_cache[CACHE_N];
static uint32_t       s_lru_clock;
static tile_bitmap_t *s_bg_tile;  // plain background
static bool           s_have_worker;
static atomic_uint    s_worked;  // tiles the worker has finished
static unsigned       s_last_worked;
static map_painter_t *s_painter, *s_tile_painter;

static void find_flat(tile_bitmap_t *t)
{
    for (int by = 0; by < BLOCKS; by++) {
        for (int bx = 0; bx < BLOCKS; bx++) {
            // One pixel past the block too: its last ones blend with those.
            int            x0 = bx * BLOCK_PX, y0 = by * BLOCK_PX;
            int            x1    = x0 + BLOCK_PX < TILE_ROW ? x0 + BLOCK_PX : TILE_ROW - 1;
            int            y1    = y0 + BLOCK_PX < TILE_ROW ? y0 + BLOCK_PX : TILE_ROW - 1;
            const uint16_t color = t->px[y0 * TILE_ROW + x0];
            bool           flat  = true;
            for (int y = y0; y <= y1 && flat; y++)
                for (int x = x0; x <= x1 && flat; x++)
                    flat = t->px[y * TILE_ROW + x] == color;
            t->flat[by][bx] = flat ? color : NOT_FLAT;
        }
    }
}

static void render_slot(slot_t *s)
{
    bool have = map_source_render_tile(s_src, s_tile_painter, s->bitmap->px, TILE_PX, s->tx, s->ty);
    find_flat(s->bitmap);
    atomic_store(&s->state, have ? SLOT_DRAWN : SLOT_BLANK);
}

static void want(slot_t *s)
{
    atomic_store(&s->state, SLOT_WANTED);
    if (!s_have_worker)
        render_slot(s);
}

bool screen_map_work(void)
{
    slot_t *next = NULL;
    for (int i = 0; i < CACHE_N; i++)
        if (atomic_load(&s_cache[i].state) == SLOT_WANTED && (!next || s_cache[i].lru < next->lru))
            next = &s_cache[i];
    if (!next)
        return false;
    render_slot(next);
    atomic_fetch_add(&s_worked, 1);
    return true;
}

void screen_map_set_worker(void)
{
    s_have_worker = true;
}

// The bitmap for tile (tx,ty), or background until it has been rasterised. Evicts the
// least recently used slot on a miss, but none used after `keep`.
static const tile_bitmap_t *cache_get(uint32_t tx, uint32_t ty, uint32_t keep)
{
    slot_t *victim = NULL;
    for (int i = 0; i < CACHE_N; i++) {
        slot_t *s     = &s_cache[i];
        int     state = atomic_load(&s->state);
        if (state != SLOT_EMPTY && s->tx == tx && s->ty == ty) {
            if (state == SLOT_BLANK && map_source_has_arrived(s_src, tx, ty))
                want(s);
            state = atomic_load(&s->state);
            if (state != SLOT_WANTED)
                s->lru = ++s_lru_clock;
            return state == SLOT_WANTED ? s_bg_tile : s->bitmap;
        }
        if (state == SLOT_EMPTY)
            victim = victim && atomic_load(&victim->state) == SLOT_EMPTY ? victim : s;
        else if (state != SLOT_WANTED &&
                 (!victim || (atomic_load(&victim->state) != SLOT_EMPTY && s->lru < victim->lru)))
            victim = s;
    }
    if (!victim || (atomic_load(&victim->state) != SLOT_EMPTY && victim->lru > keep))
        return s_bg_tile;
    if (!victim->bitmap) {
        victim->bitmap = heap_caps_malloc(sizeof(tile_bitmap_t), MALLOC_CAP_SPIRAM);
        if (!victim->bitmap)
            return s_bg_tile;  // PSRAM momentarily exhausted: retry next frame
    }
    victim->tx  = tx;
    victim->ty  = ty;
    victim->lru = ++s_lru_clock;
    want(victim);
    return atomic_load(&victim->state) == SLOT_WANTED ? s_bg_tile : victim->bitmap;
}

// A stacked readout: dim caption on top, value below. Returns the value label.
static lv_obj_t *readout(lv_obj_t *p, const char *cap, const lv_font_t *font, uint32_t color, int x,
                         int y_cap, int y_val)
{
    lv_obj_t *c = lv_label_create(p);
    lv_obj_set_style_text_font(c, &jbm_bold_26, 0);
    lv_obj_set_style_text_color(c, lv_color_hex(VROD_TEXT_DIM), 0);
    lv_label_set_text(c, cap);
    lv_obj_align(c, LV_ALIGN_TOP_MID, x, y_cap);

    lv_obj_t *v = lv_label_create(p);
    lv_obj_set_style_text_font(v, font, 0);
    lv_obj_set_style_text_color(v, lv_color_hex(color), 0);
    lv_label_set_text(v, "--");
    lv_obj_align(v, LV_ALIGN_TOP_MID, x, y_val);
    return v;
}

// A frame around a value - just the TOP of the gauge's gear-selector shape
// (flat top + splayed sides, open bottom), baked like gear_indicator: a white
// outline that is thick + opaque in the middle and tapers thinner + fades to
// transparent at the ends, rotated to sit tangent to the fuel arc's E/F ends.
// Buffer is generous (220x200) so the wide shape still fits once rotated ~44 deg
// at the E/F ends. The shape is the gauge selector widened ~1.35x horizontally
// (longer flat top + more splay), centred on the pivot at (110,100).
#define CHIP_W    220
#define CHIP_H    200
#define CHIP_CX   110.0f  // shape centre in buffer-local coords (= CHIP_W/2)
#define CHIP_CY   100.0f
#define CHIP_SPAN 105.0f  // centre-to-end taper/fade span
static const lv_point_precise_t k_chip_top[] = {
    {13, 126}, {45, 86},               // left diagonal side
    {52, 81},  {60, 78},   {71, 76},   // smooth left shoulder
    {110, 75},                         // flat top
    {149, 76}, {160, 78},  {168, 81},  // smooth right shoulder
    {175, 86}, {207, 126},             // right diagonal side
};

static void bake_chip(uint8_t *buf, float deg)
{
    memset(buf, 0, (size_t)CHIP_W * CHIP_H * 4);
    float a = deg * (float)M_PI / 180.0f, ca = cosf(a), sa = sinf(a);
    int   n = sizeof(k_chip_top) / sizeof(k_chip_top[0]);
    for (int i = 0; i < n - 1; i++) {
        float x0 = (float)k_chip_top[i].x, y0 = (float)k_chip_top[i].y;
        float x1 = (float)k_chip_top[i + 1].x, y1 = (float)k_chip_top[i + 1].y;
        int   steps = (int)hypotf(x1 - x0, y1 - y0) + 1;
        for (int s = 0; s <= steps; s++) {
            float t  = (float)s / (float)steps;
            float px = x0 + (x1 - x0) * t, py = y0 + (y1 - y0) * t;
            // Width taper + alpha fade from the shape centre, like the gauge.
            float d  = fabsf(px - CHIP_CX);
            float tw = fminf(d / CHIP_SPAN, 1.0f);
            float r  = 2.8f - 1.9f * tw;  // ~5.6 px centre -> ~1.8 px ends
            float ta = fminf(fmaxf((d - 46.0f) / (CHIP_SPAN - 46.0f), 0.0f), 1.0f);
            float al = 255.0f * (1.0f - ta);
            // Rotate around the shape centre.
            float rx = px - CHIP_CX, ry = py - CHIP_CY;
            sprite_stamp_disk_max(buf, CHIP_W, CHIP_H, CHIP_CX + rx * ca - ry * sa,
                                  CHIP_CY + rx * sa + ry * ca, r, al, 0xFFFFFF);
        }
    }
}

static lv_obj_t *chip(lv_obj_t *p, const lv_font_t *font, uint32_t color, int x, int y,
                      uint8_t *buf, lv_image_dsc_t *dsc, float deg, const char *cap)
{
    lv_obj_t *f = lv_obj_create(p);
    lv_obj_remove_style_all(f);
    lv_obj_set_size(f, CHIP_W, CHIP_H);
    lv_obj_align(f, LV_ALIGN_TOP_MID, x, y);
    lv_obj_remove_flag(f, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_clip_corner(f, false, 0);

    if (buf) {
        bake_chip(buf, deg);
        sprite_dsc_init_argb(dsc, buf, CHIP_W, CHIP_H);
        lv_obj_t *img = lv_image_create(f);
        lv_image_set_src(img, dsc);
        lv_obj_set_pos(img, 0, 0);
        lv_obj_remove_flag(img, LV_OBJ_FLAG_CLICKABLE);
    }

    const int   rot = (int)lroundf(deg * 10.0f);  // LVGL rotation is 0.1 deg units
    const float a   = deg * (float)M_PI / 180.0f;
    // Frame axes (rotated): "up" points toward the flat top, "down" to the open
    // bottom. Value rides just above centre, caption sits below it, both tilted
    // with the frame.
    const float ux = sinf(a), uy = -cosf(a);
    const int   cx = 0, cyb = (int)CHIP_CY - CHIP_H / 2;  // frame-centre align offset

    if (cap) {
        lv_obj_t *c = lv_label_create(f);
        lv_obj_set_style_text_font(c, &jbm_bold_26, 0);
        lv_obj_set_style_text_color(c, lv_color_hex(VROD_TEXT_DIM), 0);
        lv_label_set_text(c, cap);
        lv_obj_set_style_transform_pivot_x(c, LV_PCT(50), 0);
        lv_obj_set_style_transform_pivot_y(c, LV_PCT(50), 0);
        lv_obj_set_style_transform_rotation(c, rot, 0);
        lv_obj_set_style_transform_scale_x(c, 160, 0);  // ~x1.6 smaller (256 = 1x)
        lv_obj_set_style_transform_scale_y(c, 160, 0);
        // Above the frame's flat top (outside the shape), tilted with the frame.
        lv_obj_align(c, LV_ALIGN_CENTER, cx + (int)lroundf(44.0f * ux),
                     cyb + (int)lroundf(44.0f * uy));
    }

    lv_obj_t *v = lv_label_create(f);
    lv_obj_set_style_text_font(v, font, 0);
    lv_obj_set_style_text_color(v, lv_color_hex(color), 0);
    lv_label_set_text(v, "--");
    lv_obj_set_style_transform_pivot_x(v, LV_PCT(50), 0);
    lv_obj_set_style_transform_pivot_y(v, LV_PCT(50), 0);
    lv_obj_set_style_transform_rotation(v, rot, 0);
    // Centre on the frame's centroid (= pivot); the tilt is applied about the
    // label centre. The caption now lives above the shape, so no offset needed.
    lv_obj_align(v, LV_ALIGN_CENTER, cx, cyb);
    return v;
}

// Place a chip on the "edge" arc: a circle concentric with the round bezel
// (centre 400,400) at the SAME gap from it as the fuel arc (~33 px), so gear
// and temp stick to the screen edge alongside the arc. Position is an angle
// from straight-right; 90 deg is bottom-centre, and a LARGER angle slides the
// frame up-and-out along the left edge (a smaller one down-and-in toward
// centre). The tilt is the arc tangent there, so the frame follows the curve.
#define CHIP_EDGE_R 343.0f
static lv_obj_t *edge_chip(lv_obj_t *p, const lv_font_t *font, uint32_t color, float ang,
                           uint8_t *buf, lv_image_dsc_t *dsc, const char *cap)
{
    float a = ang * (float)M_PI / 180.0f;
    int   x = (int)lroundf(400.0f + CHIP_EDGE_R * cosf(a)) - 400;
    int   y = (int)lroundf(400.0f + CHIP_EDGE_R * sinf(a) - CHIP_CY);
    return chip(p, font, color, x, y, buf, dsc, ang - 90.0f, cap);
}

lv_obj_t *screen_map_create(map_source_t *src, int w, int h)
{
    (void)w;
    (void)h;
    s_src        = src;
    s_front      = 0;
    s_back_ready = -1;
    s_have_last  = false;

    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(scr, lv_color_black(), 0);
    lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    // Two map buffers (top region). PSRAM: 800x505 RGB565 = 808 KB each. Sim
    // shim maps heap_caps to malloc. Start on background for a clean first frame.
    for (int i = 0; i < 2; i++) {
        s_buf[i] = heap_caps_malloc((size_t)SCR_W * MAP_H * sizeof(uint16_t), MALLOC_CAP_SPIRAM);
        for (int p = 0; p < SCR_W * MAP_H; p++)
            s_buf[i][p] = 0x1082;  // MAP_BG565
    }
    // Shared background tile the cache falls back to when a tile buffer can't be
    // allocated: a momentary PSRAM shortage then paints clean background rather
    // than an uninitialised-scratch rainbow band or a NULL write. Tiles stay
    // lazily allocated, so the map keeps a healthy PSRAM headroom to render in.
    s_painter      = map_painter_create();
    s_tile_painter = map_painter_create();
    s_bg_tile      = heap_caps_malloc(sizeof(tile_bitmap_t), MALLOC_CAP_SPIRAM);
    if (s_bg_tile) {
        map_render_tile_data(s_painter, s_bg_tile->px, TILE_PX, NULL);
        find_flat(s_bg_tile);
    }
    for (int y = 0; y < MAP_H && y < SCR_W / 2; y++) {
        float off = (float)(SCR_W / 2 - y);
        int   x   = SCR_W / 2 - (int)sqrtf((float)(SCR_W / 2 * (SCR_W / 2)) - off * off) - 1;
        s_edge[y] = (int16_t)(x > 0 ? x : 0);
    }
    s_route_xy = heap_caps_malloc(NAV_ROUTE_MAX * 2 * sizeof(float), MALLOC_CAP_SPIRAM);
    s_canvas   = lv_canvas_create(scr);
    lv_canvas_set_buffer(s_canvas, s_buf[s_front], SCR_W, MAP_H, LV_COLOR_FORMAT_RGB565);
    lv_obj_align(s_canvas, LV_ALIGN_TOP_MID, 0, 0);

    // Off-area overlay: shown when the rider's position falls outside the baked
    // tiles (e.g. another country), where the map would otherwise be blank.
    s_no_map = lv_label_create(scr);
    lv_obj_set_style_text_font(s_no_map, &jbm_bold_26, 0);
    lv_obj_set_style_text_color(s_no_map, lv_color_hex(VROD_TEXT), 0);
    lv_obj_set_style_text_align(s_no_map, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_bg_color(s_no_map, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(s_no_map, LV_OPA_70, 0);
    lv_obj_set_style_pad_all(s_no_map, 12, 0);
    lv_obj_set_style_radius(s_no_map, 8, 0);
    lv_label_set_text(s_no_map, map_source_is_remote(src) ? "WAITING FOR MAP\nFROM PHONE"
                                                          : "NO MAP\nFOR THIS AREA");
    lv_obj_align(s_no_map, LV_ALIGN_TOP_MID, 0, MAP_H / 2 - 90);
    lv_obj_add_flag(s_no_map, LV_OBJ_FLAG_HIDDEN);

    // GPS satellite badge, bottom-left of the map (near the chord, inside the
    // bezel). Hidden until a module reports; a rounded dark pill keeps it legible
    // over the map.
    s_sat = lv_label_create(scr);
    lv_obj_set_style_text_font(s_sat, &jbm_bold_26, 0);
    lv_obj_set_style_text_color(s_sat, lv_color_hex(VROD_TEXT), 0);
    lv_obj_set_style_bg_color(s_sat, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(s_sat, LV_OPA_70, 0);
    lv_obj_set_style_pad_hor(s_sat, 10, 0);
    lv_obj_set_style_pad_ver(s_sat, 4, 0);
    lv_obj_set_style_radius(s_sat, 12, 0);
    lv_label_set_text(s_sat, "SAT --");
    lv_obj_align(s_sat, LV_ALIGN_TOP_LEFT, 16, MAP_H - 46);  // bottom-left, inside the bezel
    lv_obj_add_flag(s_sat, LV_OBJ_FLAG_HIDDEN);

    // Phone-link dot in the readout strip (between fuel and temp): a small blue
    // disc shown while a phone is connected over BLE. Hidden until told.
    s_bt = lv_obj_create(scr);
    lv_obj_remove_style_all(s_bt);
    lv_obj_set_size(s_bt, 18, 18);
    lv_obj_set_style_radius(s_bt, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(s_bt, lv_color_hex(VROD_BLUE_HIGH_BEAM), 0);
    lv_obj_set_style_bg_opa(s_bt, LV_OPA_COVER, 0);
    lv_obj_align(s_bt, LV_ALIGN_BOTTOM_MID, 170,
                 -63);  // mirrors the fuel pump icon (E end) on the F side
    lv_obj_add_flag(s_bt, LV_OBJ_FLAG_HIDDEN);

    nav_banner_create(scr, MAP_H);

    lv_obj_t *div = lv_obj_create(scr);
    lv_obj_remove_style_all(div);
    lv_obj_set_size(div, 720, 2);
    lv_obj_set_style_bg_color(div, lv_color_hex(0x2A2E36), 0);
    lv_obj_set_style_bg_opa(div, LV_OPA_COVER, 0);
    lv_obj_align(div, LV_ALIGN_TOP_MID, 0, MAP_H + 2);

    // Warning-lamp row just under the map (same lamps as the gauge's chevrons).
    static const lamp_id_t LAMPS[] = {LAMP_OIL,     LAMP_ENGINE,      LAMP_ABS,
                                      LAMP_BATTERY, LAMP_IMMOBILISER, LAMP_BEAM};
    // Full-width segmented shift-light RPM bar across the very top of the info
    // section (the extra room comes from the smaller map).
    s_rpm_bar = rpm_bar_create(scr);
    lv_obj_align(s_rpm_bar, LV_ALIGN_TOP_MID, 0, MAP_H + 14);

    s_warn = warning_lights_create(scr, LAMPS, 6, WARN_LAYOUT_ROW);
    lv_obj_align(s_warn, LV_ALIGN_TOP_MID, 0, MAP_H + 46);

    // Turn-signal arrows flanking the lamp row; lit green when active.
    s_turn_l = lv_label_create(scr);
    lv_obj_set_style_text_font(s_turn_l, &mdi_60, 0);
    lv_obj_set_style_text_color(s_turn_l, lv_color_hex(VROD_ARROW_OFF), 0);
    lv_label_set_text(s_turn_l, ICON_ARROW_L);
    lv_obj_align(s_turn_l, LV_ALIGN_TOP_MID, -332, MAP_H + 17);
    s_turn_r = lv_label_create(scr);
    lv_obj_set_style_text_font(s_turn_r, &mdi_60, 0);
    lv_obj_set_style_text_color(s_turn_r, lv_color_hex(VROD_ARROW_OFF), 0);
    lv_label_set_text(s_turn_r, ICON_ARROW_R);
    lv_obj_align(s_turn_r, LV_ALIGN_TOP_MID, 332, MAP_H + 17);

    // GEAR (left) + TEMP (right) in gear-selector frames stuck to the E/F edges,
    // rotated tangent to the arc. Baked ARGB (thick/opaque centre -> thin/faded
    // ends) so they match the gauge's frame exactly.
    static uint8_t       *gbuf, *tbuf;
    static lv_image_dsc_t gdsc, tdsc;
    gbuf = heap_caps_malloc((size_t)CHIP_W * CHIP_H * 4, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    tbuf = heap_caps_malloc((size_t)CHIP_W * CHIP_H * 4, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    // GEAR (left) + TEMP (right) on the edge arc, just up-and-out from the fuel
    // E/F ends. Angles mirror about 90 deg (bottom-centre).
    s_gear_v = edge_chip(scr, &jbm_bold_45, VROD_ORANGE, 143.0f, gbuf, &gdsc, "GEAR");
    s_temp_v = edge_chip(scr, &jbm_bold_33, VROD_TEXT, 37.0f, tbuf, &tdsc, "TEMP");

    s_speed_v = lv_label_create(scr);
    lv_obj_set_style_text_font(s_speed_v, &jbm_bold_90, 0);
    lv_obj_set_style_text_color(s_speed_v, lv_color_hex(VROD_TEXT), 0);
    lv_label_set_text(s_speed_v, "0");
    lv_obj_align(s_speed_v, LV_ALIGN_TOP_MID, 0, MAP_H + 125);
    s_speed_u = lv_label_create(scr);
    lv_obj_set_style_text_font(s_speed_u, &jbm_bold_26, 0);
    lv_obj_set_style_text_color(s_speed_u, lv_color_hex(VROD_TEXT_DIM), 0);
    lv_label_set_text(s_speed_u, "MPH");
    lv_obj_align(s_speed_u, LV_ALIGN_TOP_MID, 0, MAP_H + 197);

    // Compact fuel arc at the bottom - the same segmented E..F arc as the full
    // gauge, ~1.5x smaller so the map strip has room to breathe.
    s_fuel_arc = fuel_arc_create_compact(scr);
    lv_obj_align(s_fuel_arc, LV_ALIGN_BOTTOM_MID, 0, -12);

    return scr;
}

// The tiles around the rider, fetched as the view touches them.
typedef struct {
    const tile_bitmap_t *tile[GRID_N][GRID_N];  // [row][column]
    int                  tx0, ty0;
} tile_grid_t;

// How the map lands on the canvas: a point (x, y) cached-tile pixels from the rider
// goes to (px + x * c + y * s, py - x * s + y * c).
typedef struct {
    float c, s;    // cos and sin of the heading, times the zoom
    int   px, py;  // the rider on the canvas
} transform_t;

#define ROT_Q 16

// A coordinate's step per output pixel, with what it takes to divide by it fast.
typedef struct {
    int32_t  by;
    uint32_t inverse;  // 2^32 / |by|, rounded down
} step_t;

static step_t step_of(double by)
{
    int32_t  v   = (int32_t)lrint(by * (1 << ROT_Q));
    uint32_t mag = (uint32_t)abs(v);
    return (step_t){v, mag > 1 ? (uint32_t)((1ull << 32) / mag) : UINT32_MAX};
}

// How many steps from `pos` stay within a span of `size`: at least one, and never too
// many, though rounding can make it one short of the most.
static inline int32_t run_in(int32_t pos, step_t step, int32_t size)
{
    uint32_t room = (uint32_t)(step.by >= 0 ? size - 1 - pos : pos);
    return (int32_t)(((uint64_t)room * step.inverse) >> 32) + 1;
}

#define SPREAD 0x07E0F81Fu  // RGB565 with room between the channels to multiply by 0..32

static inline uint32_t spread(uint16_t p)
{
    return (p | ((uint32_t)p << 16)) & SPREAD;
}

static inline uint32_t mix(uint32_t a, uint32_t b, uint32_t k)
{
    return ((a * (32 - k) + b * k) >> 5) & SPREAD;
}

// The tile's colour at (u, v), Q16 px, between its four nearest pixels.
static inline uint16_t sample(const uint16_t *px, int32_t u, int32_t v)
{
    const uint16_t *p = &px[(v >> ROT_Q) * TILE_ROW + (u >> ROT_Q)];
    uint16_t        a = p[0], b = p[1], c = p[TILE_ROW], d = p[TILE_ROW + 1];
    if (a == b && a == c && a == d)
        return a;
    uint32_t fx = ((uint32_t)u >> (ROT_Q - 5)) & 31, fy = ((uint32_t)v >> (ROT_Q - 5)) & 31;
    uint32_t m = mix(mix(spread(a), spread(b), fx), mix(spread(c), spread(d), fx), fy);
    return (uint16_t)(m | (m >> 16));
}

// `n` pixels of one tile. Most of a map is flat colour, so it goes block by block and
// fills the flat ones without reading them.
static void draw_run(uint16_t *out, const tile_bitmap_t *tile, int32_t u, int32_t v, step_t du,
                     step_t dv, int32_t n)
{
    const int32_t size = BLOCK_PX << ROT_Q;
    while (n > 0) {
        int32_t k  = run_in(u & (size - 1), du, size);
        int32_t kv = run_in(v & (size - 1), dv, size);
        k          = kv < k ? kv : k;
        k          = n < k ? n : k;
        n -= k;
        uint16_t flat = tile->flat[(v >> ROT_Q) / BLOCK_PX][(u >> ROT_Q) / BLOCK_PX];
        if (flat != NOT_FLAT) {
            u += k * du.by;
            v += k * dv.by;
            while (k-- > 0)
                *out++ = flat;
            continue;
        }
        for (; k > 0; k--) {
            *out++ = sample(tile->px, u, v);
            u += du.by;
            v += dv.by;
        }
    }
}

// Draw the tiles around (cx, cy) through `t`, from row `top` down.
//
// Fixed-point (Q16): cos/sin are computed once, then each source coord advances
// by a constant per output pixel, no per-pixel float. Reading the cached tiles
// directly, instead of composing them into an upright buffer first, saves a whole
// pass over PSRAM, which is what bounds the frame rate. So does going strip by
// strip: with the map turned sideways every pixel of a row comes from another cache
// line, and a strip is narrow enough for the next row to find them still there.
#define STRIP_W 128
static bool draw_tiles(uint16_t *dst, double cx, double cy, double heading_deg, double zoom,
                       const transform_t *t, int top)
{
    tile_grid_t g = {.tx0 = (int)floor(cx) - GRID_N / 2 + (cx - floor(cx) >= 0.5),
                     .ty0 = (int)floor(cy) - GRID_N / 2 + (cy - floor(cy) >= 0.5)};

    const double  a  = heading_deg * M_PI / 180.0;
    const step_t  ca = step_of(cos(a) / zoom), sa = step_of(sin(a) / zoom);
    const int32_t half = 1 << (ROT_Q - 1);  // pixel centres lie at .5
    // The rider, which the whole view hangs on, to 1/65536 px: it glides, not steps.
    const int32_t cu   = (int32_t)lrint((cx - g.tx0) * TILE_PX * (1 << ROT_Q)) - half;
    const int32_t cv   = (int32_t)lrint((cy - g.ty0) * TILE_PX * (1 << ROT_Q)) - half;
    const int32_t size = TILE_PX << ROT_Q;
    for (int strip = 0; strip < SCR_W; strip += STRIP_W) {
        for (int y = top; y < MAP_H; y++) {
            // Nothing outside the round panel can be seen.
            int32_t x   = s_edge[y] > strip ? s_edge[y] : strip;
            int32_t end = SCR_W - s_edge[y] < strip + STRIP_W ? SCR_W - s_edge[y] : strip + STRIP_W;
            int32_t rx = x - t->px, ry = y - t->py;
            int32_t u = cu + rx * ca.by - ry * sa.by + (ca.by - sa.by) / 2;  // in the grid, Q16 px
            int32_t v = cv + rx * sa.by + ry * ca.by + (sa.by + ca.by) / 2;
            uint16_t *out = &dst[y * SCR_W + x];
            for (int32_t left = end - x; left > 0;) {
                int32_t               col = u / size, row = v / size;
                const tile_bitmap_t **src = &g.tile[row][col];
                if (!*src) {
                    *src = cache_get((uint32_t)(g.tx0 + col), (uint32_t)(g.ty0 + row), UINT32_MAX);
                    if (!*src)
                        return false;
                }
                int32_t tu = u - col * size, tv = v - row * size;
                int32_t n = run_in(tu, ca, size), nv = run_in(tv, sa, size);
                n = nv < n ? nv : n;
                n = left < n ? left : n;
                draw_run(out, *src, tu, tv, ca, sa, n);
                u += n * ca.by;
                v += n * sa.by;
                out += n;
                left -= n;
            }
        }
    }
    return true;
}

#define ROUTE_W        14
#define ROUTE_CASING_W 22
#define ROUTE_COLOR    MAP_RGB565(0x22, 0x99, 0xFF)  // VROD_BLUE_HIGH_BEAM
#define ROUTE_CASING   MAP_RGB565(0x0B, 0x2E, 0x52)
#define ROUTE_PASSED   MAP_RGB565(0x3A, 0x47, 0x57)

// The route where it lies on the canvas.
static void place_route(double cx, double cy, const transform_t *t)
{
    const float   k  = (float)TILE_PX / MAP_TILE_EXTENT;
    const int32_t ox = (int32_t)lrint(cx * MAP_TILE_EXTENT);
    const int32_t oy = (int32_t)lrint(cy * MAP_TILE_EXTENT);
    for (int i = 0; i < s_route_n; i++) {
        float x = (float)(s_route[i].x - ox) * k, y = (float)(s_route[i].y - oy) * k;
        s_route_xy[i * 2]     = (float)t->px + x * t->c + y * t->s;
        s_route_xy[i * 2 + 1] = (float)t->py - x * t->s + y * t->c;
    }
}

static void draw_route(uint16_t *dst, int first, int last, uint16_t color, float width)
{
    if (last > first)
        map_render_line(s_painter, dst, SCR_W, MAP_H, &s_route_xy[first * 2], last - first + 1,
                        color, width);
}

// The rider: an arrowhead while the heading is known, else a disc.
static void draw_rider(uint16_t *dst, const transform_t *t, bool heading_known)
{
    static const float X[] = {0, 21, 0, -21}, Y[] = {-27, 23, 12, 23};
    static const float GROW[]  = {1.35f, 1.0f};
    const uint16_t     color[] = {0x0000, MAP_RGB565(0xFF, 0x66, 0x00)};  // VROD_ORANGE
    for (int pass = 0; pass < 2; pass++) {
        if (!heading_known) {
            map_render_line(s_painter, dst, SCR_W, MAP_H,
                            (const float[]){(float)t->px, (float)t->py}, 1, color[pass],
                            pass ? 38 : 48);
            continue;
        }
        float x[4], y[4];
        for (int i = 0; i < 4; i++) {
            x[i] = (float)t->px + X[i] * GROW[pass];
            y[i] = (float)t->py + 2 + (Y[i] - 2) * GROW[pass];
        }
        map_render_polygon(s_painter, dst, SCR_W, MAP_H, x, y, 4, color[pass]);
    }
}

void screen_map_set_route(const nav_point_t *pt, int n, int passed)
{
    if (pt == s_route && n == s_route_n && passed == s_route_passed)
        return;
    s_route        = pt;
    s_route_n      = n;
    s_route_passed = passed;
    s_have_last    = false;
}

void screen_map_set_covered(int rows)
{
    if (rows == s_covered)
        return;
    s_covered   = rows;
    s_have_last = false;
}

static bool view_moved(const map_view_t *v)
{
    if (!s_have_last || (v->heading_deg < 0) != (s_last.heading_deg < 0))
        return true;
    double dpx  = hypot((v->tx - s_last.tx) * TILE_PX, (v->ty - s_last.ty) * TILE_PX);
    double turn = fabs(remainder(v->heading_deg - s_last.heading_deg, 360.0));
    return dpx * v->zoom >= MOVE_THRESH_PX || turn > 0.2 ||
           fabs(v->zoom / s_last.zoom - 1.0) > 0.003;
}

// Ask for the tiles just beyond the view, where the map will move or turn to next.
static void want_ahead(double cx, double cy, const transform_t *t, uint32_t keep)
{
    const float zoom2 = t->c * t->c + t->s * t->s;
    for (int i = 0; i < 12; i++) {
        // Points around the panel's edge, as seen from the rider, back onto the map.
        float a = (float)i * (float)M_PI / 6, r = SCR_W / 2 + AHEAD_PX;
        float x = SCR_W / 2 + r * sinf(a) - (float)t->px;
        float y = SCR_W / 2 - r * cosf(a);
        y       = (y > MAP_H + AHEAD_PX ? MAP_H + AHEAD_PX : y) - (float)t->py;
        float u = (x * t->c - y * t->s) / zoom2 / TILE_PX,
              v = (x * t->s + y * t->c) / zoom2 / TILE_PX;
        cache_get((uint32_t)(cx + u), (uint32_t)(cy + v), keep);
    }
}

bool screen_map_render(const map_view_t *v)
{
    if (!s_buf[0])
        return false;
    uint32_t generation = map_source_generation(s_src);
    unsigned worked     = atomic_load(&s_worked);
    if (!view_moved(v) && generation == s_last_generation && worked == s_last_worked)
        return false;

    bool   heading_up = v->heading_deg >= 0;
    double heading    = heading_up ? v->heading_deg : 0.0;
    double zoom       = fmin(fmax(v->zoom, MAP_ZOOM_MIN), MAP_ZOOM_MAX);
    double a          = heading * M_PI / 180.0;

    const transform_t t      = {.c  = (float)(cos(a) * zoom),
                                .s  = (float)(sin(a) * zoom),
                                .px = SCR_W / 2,
                                .py = heading_up ? RIDER_Y_AHEAD : RIDER_Y_CENTER};
    const uint32_t    before = s_lru_clock;
    int               back   = 1 - s_front;
    uint16_t         *dst    = s_buf[back];
    if (!draw_tiles(dst, v->tx, v->ty, heading, zoom, &t, s_covered))
        return false;  // out of memory; keep the last frame and retry
    if (s_route_n > 1 && s_route_xy) {
        int last = s_route_n - 1, now = s_route_passed > last ? last : s_route_passed;
        place_route(v->tx, v->ty, &t);
        draw_route(dst, 0, now, ROUTE_PASSED, ROUTE_W);
        draw_route(dst, now, last, ROUTE_CASING, ROUTE_CASING_W);
        draw_route(dst, now, last, ROUTE_COLOR, ROUTE_W);
    }
    draw_rider(dst, &t, heading_up);

    s_back_ready      = back;
    s_have_last       = true;
    s_last            = *v;
    s_last_generation = generation;
    s_last_worked     = worked;
    if (s_have_worker)
        want_ahead(v->tx, v->ty, &t, before);
    return true;
}

void screen_map_set_no_coverage(bool off_area)
{
    static int last = -1;  // cache: avoid re-invalidating the label every frame
    if (last == (int)off_area)
        return;
    last = (int)off_area;
    if (off_area)
        lv_obj_remove_flag(s_no_map, LV_OBJ_FLAG_HIDDEN);
    else
        lv_obj_add_flag(s_no_map, LV_OBJ_FLAG_HIDDEN);
}

void screen_map_set_nav_source(map_nav_source_t src, int sats, bool fix)
{
    static int last_src = -1, last_sats = -2, last_fix = -1;
    if (last_src == (int)src && last_sats == sats && last_fix == (int)fix)
        return;
    last_src  = (int)src;
    last_sats = sats;
    last_fix  = (int)fix;

    lv_obj_remove_flag(s_sat, LV_OBJ_FLAG_HIDDEN);
    uint32_t c;
    if (src == MAP_NAV_PHONE) {
        lv_label_set_text(s_sat, "BT");
        c = VROD_BLUE_HIGH_BEAM;
    } else if (src == MAP_NAV_MODULE) {
        // <4 can't fix (red), 4-5 marginal (amber), >=6 / any fix good (green).
        lv_label_set_text_fmt(s_sat, "SAT %d", sats);
        c = (fix || sats >= 6) ? VROD_GREEN_SIGNAL : (sats >= 4) ? VROD_ORANGE : VROD_RED;
    } else {
        lv_label_set_text(s_sat, "no fix");
        c = VROD_TEXT_DIM;
    }
    lv_obj_set_style_text_color(s_sat, lv_color_hex(c), 0);
}

void screen_map_set_phone_link(bool connected)
{
    static int last = -1;
    if (last == (int)connected)
        return;
    last = (int)connected;
    if (connected)
        lv_obj_remove_flag(s_bt, LV_OBJ_FLAG_HIDDEN);
    else
        lv_obj_add_flag(s_bt, LV_OBJ_FLAG_HIDDEN);
}

void screen_map_commit(const vehicle_data_t *data, const settings_t *settings)
{
    if (s_back_ready >= 0) {
        lv_canvas_set_buffer(s_canvas, s_buf[s_back_ready], SCR_W, MAP_H, LV_COLOR_FORMAT_RGB565);
        lv_obj_invalidate(s_canvas);
        s_front      = s_back_ready;
        s_back_ready = -1;
    }

    lv_label_set_text_fmt(s_temp_v, "%d\xC2\xB0%s",
                          units_temp_display(data->engine_temp_c, settings->temp_units),
                          units_temp_label(settings->temp_units));
    if (data->gear == GEAR_NEUTRAL)
        lv_label_set_text(s_gear_v, "N");
    else if (data->gear >= GEAR_1 && data->gear <= GEAR_6)
        lv_label_set_text_fmt(s_gear_v, "%d", (int)data->gear);
    else
        lv_label_set_text(s_gear_v, "-");
    lv_label_set_text_fmt(s_speed_v, "%d", units_speed_display(data->speed_mph, settings->units));
    lv_label_set_text(s_speed_u, units_speed_label(settings->units));
    rpm_bar_set_rpm(s_rpm_bar, data->rpm);
    fuel_arc_set_level(s_fuel_arc, data->fuel_level);

    // Turn arrows: green when active, dim otherwise. Cached (house rule).
    static int last_tl = -1, last_tr = -1;
    if (last_tl != data->turn_left) {
        last_tl = data->turn_left;
        lv_obj_set_style_text_color(
            s_turn_l, lv_color_hex(data->turn_left ? VROD_GREEN_SIGNAL : VROD_ARROW_OFF), 0);
    }
    if (last_tr != data->turn_right) {
        last_tr = data->turn_right;
        lv_obj_set_style_text_color(
            s_turn_r, lv_color_hex(data->turn_right ? VROD_GREEN_SIGNAL : VROD_ARROW_OFF), 0);
    }

    warning_lights_update(s_warn, data);
}
