#include "nav_banner.h"
#include "theme.h"
#include "widget_util.h"

#include <stdio.h>
#include <string.h>

LV_FONT_DECLARE(jbm_bold_45);
LV_FONT_DECLARE(jbm_bold_26);

#define ICON_PX 72
#define ICON_W  9

// The banner fills the top of the screen edge to edge, so the round panel shapes it.
// Its contents must fit the panel's width at their height: 304 px at ROW_Y, 556 px at
// STREET_Y.
#define ROW_Y    30
#define DIST_Y   (ROW_Y + 10)
#define STREET_Y 112
#define ICON_X   (-88)
#define DIST_X   46

// Each turn as a shaft and a head, in an ICON_PX box. Left turns mirror right ones.
#define SHAFT_MAX 6
typedef struct {
    int                n;
    lv_point_precise_t shaft[SHAFT_MAX];
    lv_point_precise_t head[3];
} turn_shape_t;

static const turn_shape_t STRAIGHT = {2, {{36, 66}, {36, 8}}, {{20, 24}, {36, 8}, {52, 24}}};
static const turn_shape_t SLIGHT   = {
    3, {{28, 66}, {28, 38}, {50, 12}}, {{31, 12}, {50, 12}, {50, 31}}};
static const turn_shape_t RIGHT = {
    4, {{20, 66}, {20, 34}, {28, 26}, {62, 26}}, {{46, 10}, {62, 26}, {46, 42}}};
static const turn_shape_t SHARP = {
    3, {{22, 66}, {22, 14}, {56, 48}}, {{56, 27}, {56, 48}, {35, 48}}};
static const turn_shape_t UTURN = {6,
                                   {{18, 66}, {18, 24}, {27, 12}, {42, 12}, {51, 24}, {51, 50}},
                                   {{36, 36}, {51, 52}, {66, 36}}};
static const turn_shape_t ROUNDABOUT = {2, {{36, 68}, {36, 54}}, {{36, 68}, {36, 60}, {36, 54}}};
static const turn_shape_t ARRIVE     = {
    2, {{22, 66}, {22, 8}}, {{22, 10}, {56, 22}, {22, 36}}};  // a flag

static lv_obj_t *s_top, *s_icon, *s_shaft, *s_head, *s_ring, *s_exit, *s_dist, *s_street;
static lv_obj_t *s_bottom;

static lv_obj_t *text(lv_obj_t *parent, const lv_font_t *font, uint32_t color)
{
    lv_obj_t *l = lv_label_create(parent);
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
    lv_label_set_text(l, "");
    return l;
}

static lv_obj_t *stroke(lv_obj_t *parent)
{
    lv_obj_t *l = lv_line_create(parent);
    lv_obj_set_style_line_width(l, ICON_W, 0);
    lv_obj_set_style_line_rounded(l, true, 0);
    lv_obj_set_style_line_color(l, lv_color_hex(VROD_TEXT), 0);
    return l;
}

void nav_banner_create(lv_obj_t *scr, int map_h)
{
    // Opaque: easier to read in the sun, and cheaper than blending over the map.
    s_top = lv_obj_create(scr);
    lv_obj_remove_style_all(s_top);
    lv_obj_remove_flag(s_top, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_color(s_top, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(s_top, LV_OPA_COVER, 0);
    lv_obj_set_size(s_top, lv_pct(100), NAV_BANNER_H);
    lv_obj_align(s_top, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_add_flag(s_top, LV_OBJ_FLAG_HIDDEN);

    s_icon = lv_obj_create(s_top);
    lv_obj_remove_style_all(s_icon);
    lv_obj_set_size(s_icon, ICON_PX, ICON_PX);
    lv_obj_align(s_icon, LV_ALIGN_TOP_MID, ICON_X, ROW_Y);
    s_shaft = stroke(s_icon);
    s_head  = stroke(s_icon);
    s_ring  = lv_obj_create(s_icon);
    lv_obj_remove_style_all(s_ring);
    lv_obj_set_size(s_ring, 52, 52);
    lv_obj_set_style_radius(s_ring, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(s_ring, ICON_W - 2, 0);
    lv_obj_set_style_border_color(s_ring, lv_color_hex(VROD_TEXT), 0);
    lv_obj_align(s_ring, LV_ALIGN_TOP_MID, 0, 2);
    s_exit = text(s_ring, &jbm_bold_26, VROD_TEXT);
    lv_obj_center(s_exit);

    s_dist = text(s_top, &jbm_bold_45, VROD_TEXT);
    lv_obj_align(s_dist, LV_ALIGN_TOP_MID, DIST_X, DIST_Y);
    s_street = text(s_top, &jbm_bold_26, VROD_ICON);
    lv_label_set_long_mode(s_street, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_size(s_street, 460, 32);
    lv_obj_set_style_text_align(s_street, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(s_street, LV_ALIGN_TOP_MID, 0, STREET_Y);

    s_bottom = text(scr, &jbm_bold_26, VROD_TEXT);
    lv_obj_set_style_bg_color(s_bottom, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(s_bottom, LV_OPA_80, 0);
    lv_obj_set_style_radius(s_bottom, 14, 0);
    lv_obj_set_style_pad_hor(s_bottom, 16, 0);
    lv_obj_set_style_pad_ver(s_bottom, 4, 0);
    lv_obj_align(s_bottom, LV_ALIGN_TOP_MID, 0, map_h - 46);
    lv_obj_add_flag(s_bottom, LV_OBJ_FLAG_HIDDEN);
}

static const turn_shape_t *shape(nav_maneuver_t m, bool *left)
{
    *left = m == NAV_UTURN_LEFT || m == NAV_SHARP_LEFT || m == NAV_LEFT || m == NAV_SLIGHT_LEFT;
    switch (m) {
    case NAV_SLIGHT_RIGHT:
    case NAV_SLIGHT_LEFT:
        return &SLIGHT;
    case NAV_RIGHT:
    case NAV_LEFT:
        return &RIGHT;
    case NAV_SHARP_RIGHT:
    case NAV_SHARP_LEFT:
        return &SHARP;
    case NAV_UTURN_RIGHT:
    case NAV_UTURN_LEFT:
        return &UTURN;
    case NAV_ROUNDABOUT:
        return &ROUNDABOUT;
    case NAV_ARRIVE:
        return &ARRIVE;
    default:
        return &STRAIGHT;
    }
}

static void set_hidden(lv_obj_t *o, bool hidden)
{
    if (hidden)
        lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
    else
        lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN);
}

static void draw_turn(nav_maneuver_t m, uint8_t exit)
{
    static lv_point_precise_t shaft[SHAFT_MAX], head[3];  // lv_line keeps the pointers
    bool                      left;
    const turn_shape_t       *t = shape(m, &left);
    for (int i = 0; i < t->n; i++)
        shaft[i] =
            (lv_point_precise_t){left ? ICON_PX - t->shaft[i].x : t->shaft[i].x, t->shaft[i].y};
    for (int i = 0; i < 3; i++)
        head[i] = (lv_point_precise_t){left ? ICON_PX - t->head[i].x : t->head[i].x, t->head[i].y};
    lv_line_set_points(s_shaft, shaft, (uint32_t)t->n);
    lv_line_set_points(s_head, head, 3);
    lv_obj_invalidate(s_icon);
    set_hidden(s_ring, m != NAV_ROUNDABOUT);
    if (exit)
        lv_label_set_text_fmt(s_exit, "%u", (unsigned)exit);
    else
        lv_label_set_text(s_exit, "");
}

static void set_text(lv_obj_t *label, const char *s)
{
    if (strcmp(lv_label_get_text(label), s) != 0)
        lv_label_set_text(label, s);
}

void nav_banner_update(const nav_guidance_t *g, display_units_t units)
{
    static int last_state = NAV_OFF, last_maneuver = -1, last_exit = -1;

    if (last_state != (int)g->state) {
        last_state = (int)g->state;
        set_hidden(s_top, g->state == NAV_OFF);
        set_hidden(s_bottom, g->state != NAV_ON);
    }
    if (g->state == NAV_OFF)
        return;

    nav_maneuver_t m = g->state == NAV_ON ? g->maneuver : NAV_ARRIVE;
    set_hidden(s_icon, g->state == NAV_REROUTING);
    if (last_maneuver != (int)m || last_exit != (int)g->exit) {
        last_maneuver = (int)m;
        last_exit     = (int)g->exit;
        draw_turn(m, g->exit);
    }

    char buf[64];
    if (g->state == NAV_REROUTING) {
        set_text(s_dist, "NEW ROUTE");
        lv_obj_align(s_dist, LV_ALIGN_TOP_MID, 0, DIST_Y);
        set_text(s_street, "");
        return;
    }
    lv_obj_align(s_dist, LV_ALIGN_TOP_MID, DIST_X, DIST_Y);
    set_text(s_street, g->street);
    if (g->state == NAV_ARRIVED) {
        set_text(s_dist, "ARRIVED");
        return;
    }
    nav_format_distance(g->turn_m, units == UNITS_MPH, buf, sizeof(buf));
    set_text(s_dist, buf);

    char     left[16];
    uint32_t min = (g->left_s + 30) / 60;
    nav_format_distance(g->left_m, units == UNITS_MPH, left, sizeof(left));
    if (min < 60)
        snprintf(buf, sizeof(buf), "%u min  %s  %02u:%02u", (unsigned)min, left,
                 (unsigned)(g->eta_min / 60 % 24), (unsigned)(g->eta_min % 60));
    else
        snprintf(buf, sizeof(buf), "%u h %02u  %s  %02u:%02u", (unsigned)(min / 60),
                 (unsigned)(min % 60), left, (unsigned)(g->eta_min / 60 % 24),
                 (unsigned)(g->eta_min % 60));
    set_text(s_bottom, buf);
}
