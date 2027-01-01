#include "map_render.h"
#include "esp_heap_caps.h"
#include "map_style.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

// Everything is drawn in two steps: shapes of one colour add up in a coverage mask
// (0..FULL per pixel), then the mask is painted in that colour. Blending each shape
// straight into the picture would blend twice where the segments of a road overlap,
// and every joint would show.
#define FULL 32

#define MAX_POLY 1024

struct map_painter {
    uint8_t *mask;             // cleared again by paint()
    int16_t *acc;              // for polygons, a column wider; zero between them
    int16_t *lo, *hi;          // what each row has covered, inclusive
    int      mask_px, mask_h;  // allocated: grown to the largest canvas seen
    int      top, bottom;      // rows touched since the last paint
    int32_t  xs[MAX_POLY], ys[MAX_POLY];
};

typedef struct {
    map_painter_t *p;
    uint16_t      *buf;
    int            w, h;
} canvas_t;

map_painter_t *map_painter_create(void)
{
    return heap_caps_calloc(1, sizeof(map_painter_t), MALLOC_CAP_SPIRAM);
}

static bool mask_begin(const canvas_t *c)
{
    if (c->w * c->h > c->p->mask_px || c->h > c->p->mask_h) {
        heap_caps_free(c->p->mask);
        heap_caps_free(c->p->acc);
        heap_caps_free(c->p->lo);
        heap_caps_free(c->p->hi);
        c->p->mask_px = c->w * c->h;
        c->p->mask_h  = c->h;
        c->p->mask    = heap_caps_calloc(1, (size_t)c->p->mask_px, MALLOC_CAP_SPIRAM);
        c->p->acc     = heap_caps_calloc((size_t)(c->p->mask_px + c->p->mask_h), sizeof(*c->p->acc),
                                         MALLOC_CAP_SPIRAM);
        c->p->lo = heap_caps_malloc((size_t)c->p->mask_h * sizeof(*c->p->lo), MALLOC_CAP_SPIRAM);
        c->p->hi = heap_caps_malloc((size_t)c->p->mask_h * sizeof(*c->p->hi), MALLOC_CAP_SPIRAM);
        if (!c->p->mask || !c->p->acc || !c->p->lo || !c->p->hi) {
            c->p->mask_px = c->p->mask_h = 0;
            return false;
        }
    }
    for (int y = 0; y < c->h; y++) {
        c->p->lo[y] = INT16_MAX;
        c->p->hi[y] = -1;
    }
    c->p->top    = c->h;
    c->p->bottom = -1;
    return true;
}

static inline void touch(const canvas_t *c, int y, int xa, int xb)
{
    if (xa < c->p->lo[y])
        c->p->lo[y] = (int16_t)xa;
    if (xb > c->p->hi[y])
        c->p->hi[y] = (int16_t)xb;
    if (y < c->p->top)
        c->p->top = y;
    if (y > c->p->bottom)
        c->p->bottom = y;
}

static inline uint16_t blend565(uint16_t under, uint16_t over, uint32_t k)
{
    uint32_t a = (under | ((uint32_t)under << 16)) & 0x07E0F81Fu;
    uint32_t b = (over | ((uint32_t)over << 16)) & 0x07E0F81Fu;
    uint32_t m = ((a * (FULL - k) + b * k) >> 5) & 0x07E0F81Fu;
    return (uint16_t)(m | (m >> 16));
}

// Masks are mostly empty or full, so they go by four pixels at a time where they can.
#define ALL(k) ((uint32_t)(k) * 0x01010101u)

static inline uint32_t load4(const void *p)
{
    uint32_t v;
    memcpy(&v, p, sizeof(v));
    return v;
}

static void paint(canvas_t *c, uint16_t color)
{
    for (int y = c->p->top; y <= c->p->bottom; y++) {
        uint8_t  *m   = &c->p->mask[y * c->w];
        uint16_t *row = &c->buf[y * c->w];
        for (int x = c->p->lo[y], end = c->p->hi[y]; x <= end;) {
            if (x + 3 <= end) {
                uint32_t four = load4(&m[x]);
                if (four == 0) {
                    x += 4;
                    continue;
                }
                if (four == ALL(FULL)) {
                    row[x] = row[x + 1] = row[x + 2] = row[x + 3] = color;
                    memset(&m[x], 0, 4);
                    x += 4;
                    continue;
                }
            }
            uint32_t k = m[x];
            if (k) {
                row[x] = k >= FULL ? color : blend565(row[x], color, k);
                m[x]   = 0;
            }
            x++;
        }
        c->p->lo[y] = INT16_MAX;
        c->p->hi[y] = -1;
    }
    c->p->top    = c->h;
    c->p->bottom = -1;
}

// A line with round ends, `r` px to each side. Pixel (i, j) has its centre at
// (i + 0.5, j + 0.5).
static void cover_line(const canvas_t *c, float x0, float y0, float x1, float y1, float r)
{
    const float outer = r + 0.5f, inner = r > 0.5f ? r - 0.5f : 0.0f;
    const float outer2 = outer * outer, inner2 = inner * inner;
    const float len = sqrtf((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0));
    const float ax = len > 0 ? (x1 - x0) / len : 0.0f, ay = len > 0 ? (y1 - y0) / len : 0.0f;
    const bool  flat  = fabsf(ay) < 0.01f;
    const float slant = flat ? 0.0f : ax / ay;
    const float reach = flat ? 0.0f : outer / fabsf(ay);
    const float left = fminf(x0, x1) - outer, right = fmaxf(x0, x1) + outer;

    int ya = (int)floorf(fminf(y0, y1) - outer), yb = (int)ceilf(fmaxf(y0, y1) + outer);
    ya = ya < 0 ? 0 : ya;
    yb = yb > c->h - 1 ? c->h - 1 : yb;
    for (int y = ya; y <= yb; y++) {
        const float py = (float)y + 0.5f - y0;
        float       lo = left, hi = right;
        if (!flat) {
            float mid = x0 + slant * py;
            lo        = fmaxf(lo, mid - reach);
            hi        = fminf(hi, mid + reach);
        }
        int xa = lo<0 ? 0 : (int)lo, xb = hi>(float)(c->w - 1) ? c->w - 1 : (int)hi;
        if (xa > xb)
            continue;
        touch(c, y, xa, xb);
        uint8_t *m = &c->p->mask[y * c->w];
        // In from both ends over the soft edge; all between is fully covered.
        for (int dir = 1; dir >= -1; dir -= 2) {
            int   x  = dir > 0 ? xa : xb;
            float px = (float)x + 0.5f - x0;
            for (; x >= xa && x <= xb; x += dir, px += (float)dir) {
                float along = px * ax + py * ay, d2;
                if (along < 0) {
                    d2 = px * px + py * py;
                } else if (along > len) {
                    float ex = px - ax * len, ey = py - ay * len;
                    d2 = ex * ex + ey * ey;
                } else {
                    float d = px * ay - py * ax;
                    d2      = d * d;
                }
                if (d2 <= inner2)
                    break;
                if (d2 >= outer2)
                    continue;
                uint8_t k = (uint8_t)((outer - sqrtf(d2)) * FULL);
                if (k > m[x])
                    m[x] = k > FULL ? FULL : k;
            }
            if (dir > 0)
                xa = x;
            else
                xb = x;
        }
        for (int x = xa; x <= xb; x++)
            m[x] = FULL;
    }
}

// Polygons are filled by what each edge adds to the coverage of the pixels right of it,
// in whole 1/256ths of a pixel so that it cancels out exactly once the shape is closed.
// That visits each edge once, however tall the shape. Even-odd.
#define ONE 256

// An edge's part within one row: it goes from xa to xb and down by dy (signed).
static inline void add_edge(int16_t *acc, int w, int32_t xa, int32_t xb, int32_t dy)
{
    if (xa > xb) {
        int32_t t = xa;
        xa        = xb;
        xb        = t;
    }
    if (xa >= w * ONE)
        return;
    if (xb <= 0) {
        acc[0] = (int16_t)(acc[0] + dy);
        return;
    }
    const int32_t width = xb - xa;
    int32_t       left  = dy;
    for (int32_t x = xa; left != 0;) {
        int32_t cell = x < 0 ? -1 : x / ONE;
        if (cell >= w)
            return;
        int32_t next = (cell + 1) * ONE < xb ? (cell + 1) * ONE : xb;
        int32_t part = next == xb ? left : dy * (next - x) / width;
        if (cell < 0) {
            acc[0] = (int16_t)(acc[0] + part);
        } else {
            int32_t here  = part * (2 * ONE - (x - cell * ONE) - (next - cell * ONE)) / (2 * ONE);
            acc[cell]     = (int16_t)(acc[cell] + here);
            acc[cell + 1] = (int16_t)(acc[cell + 1] + part - here);
        }
        left -= part;
        if (next == xb)
            return;
        x = next;
    }
}

static void cover_polygon(const canvas_t *c, int n)
{
    if (n < 3)
        return;
    int32_t xmin = c->p->xs[0], xmax = c->p->xs[0], ymin = c->p->ys[0], ymax = c->p->ys[0];
    for (int i = 1; i < n; i++) {
        xmin = c->p->xs[i] < xmin ? c->p->xs[i] : xmin;
        xmax = c->p->xs[i] > xmax ? c->p->xs[i] : xmax;
        ymin = c->p->ys[i] < ymin ? c->p->ys[i] : ymin;
        ymax = c->p->ys[i] > ymax ? c->p->ys[i] : ymax;
    }
    const int wide = c->w + 1;
    const int xa = xmin < 0 ? 0 : xmin / ONE, xb = xmax / ONE < c->w - 1 ? xmax / ONE : c->w - 1;
    const int ya = ymin < 0 ? 0 : ymin / ONE, yb = ymax / ONE < c->h - 1 ? ymax / ONE : c->h - 1;
    if (xmax <= 0 || ymax <= 0 || xa > xb || ya > yb)
        return;

    for (int i = 0, j = n - 1; i < n; j = i++) {
        int32_t x0 = c->p->xs[j], y0 = c->p->ys[j], x1 = c->p->xs[i], y1 = c->p->ys[i], sign = 1;
        if (y0 == y1)
            continue;
        if (y0 > y1) {
            int32_t t = y0;
            y0        = y1;
            y1        = t;
            t         = x0;
            x0        = x1;
            x1        = t;
            sign      = -1;
        }
        const float slope = (float)(x1 - x0) / (float)(y1 - y0);
        int32_t     y = y0 < 0 ? 0 : y0, end = y1 > c->h * ONE ? c->h * ONE : y1;
        int32_t     x = y == y0 ? x0 : x0 + (int32_t)((float)(y - y0) * slope);
        while (y < end) {
            int     row  = y / ONE;
            int32_t down = (row + 1) * ONE < end ? (row + 1) * ONE : end;
            int32_t to   = down == y1 ? x1 : x0 + (int32_t)((float)(down - y0) * slope);
            add_edge(&c->p->acc[row * wide], c->w, x, to, sign * (down - y));
            y = down;
            x = to;
        }
    }

    for (int y = ya; y <= yb; y++) {
        int16_t *acc = &c->p->acc[y * wide];
        uint8_t *m   = &c->p->mask[y * c->w];
        int32_t  sum = 0;
        touch(c, y, xa, xb);
        for (int x = xa; x <= xb; x++) {
            sum += acc[x];
            acc[x]    = 0;
            int32_t k = (sum < 0 ? -sum : sum) & (2 * ONE - 1);
            k         = ((k > ONE ? 2 * ONE - k : k) + ONE / FULL / 2) / (ONE / FULL);
            k += m[x];
            m[x] = (uint8_t)(k > FULL ? FULL : k);
        }
        acc[xb + 1] = 0;
    }
}

// One tile on the canvas: its top left corner and its scale.
typedef struct {
    const map_tile_t *tile;
    float             x, y, sc;
} placed_t;

// Baked areas stop exactly at the tile's far edges; the extra row and column need them
// to go on.
static inline float past_edge(int16_t v)
{
    return (float)(v == MAP_TILE_EXTENT ? v + 64 : v);
}

static void cover_feature(const canvas_t *c, const placed_t *p, const map_feature_t *f, float r)
{
    if (f->type == 1) {
        int n = f->npts < MAX_POLY ? f->npts : MAX_POLY;
        for (int i = 0; i < n; i++) {
            c->p->xs[i] = (int32_t)((p->x + past_edge(f->xy[i * 2]) * p->sc) * ONE);
            c->p->ys[i] = (int32_t)((p->y + past_edge(f->xy[i * 2 + 1]) * p->sc) * ONE);
        }
        cover_polygon(c, n);
        return;
    }
    float x0 = 0, y0 = 0;
    for (int i = 0; i < f->npts; i++) {
        float x1 = p->x + (float)f->xy[i * 2] * p->sc;
        float y1 = p->y + (float)f->xy[i * 2 + 1] * p->sc;
        if (i > 0)
            cover_line(c, x0, y0, x1, y1, r);
        x0 = x1;
        y0 = y1;
    }
}

// Bottom to top. Casings go under all the roads, so junctions stay open; roads follow
// minor to major. Minor roads go without: most of a town is minor roads.
#define CASING 0x80
static const uint8_t LAYERS[] = {
    MAP_STYLE_GREEN,
    MAP_STYLE_WATER,
    MAP_STYLE_BUILDING,
    CASING | MAP_STYLE_MID,
    CASING | MAP_STYLE_PRIMARY,
    CASING | MAP_STYLE_MAJOR,
    MAP_STYLE_MINOR,
    MAP_STYLE_MID,
    MAP_STYLE_PRIMARY,
    MAP_STYLE_MAJOR,
};

static void draw_tiles(canvas_t *c, const placed_t *p, int n)
{
    for (int i = 0; i < c->w * c->h; i++)
        c->buf[i] = MAP_BG565;
    if (!mask_begin(c))
        return;
    for (size_t l = 0; l < sizeof(LAYERS); l++) {
        const uint8_t     id     = LAYERS[l] & ~CASING;
        const bool        casing = LAYERS[l] & CASING;
        const map_style_t style  = map_style(id);
        for (int t = 0; t < n; t++) {
            float r = (float)style.width * p[t].sc * (MAP_TILE_EXTENT / 256.0f) / 2;
            if (r < 0.6f)
                r = 0.6f;
            if (casing)
                r += MAP_CASING_PX;
            for (int i = 0; i < p[t].tile->nfeat; i++)
                if (p[t].tile->feats[i].style == id)
                    cover_feature(c, &p[t], &p[t].tile->feats[i], r);
        }
        paint(c, casing ? MAP_CASING565 : style.color);
    }
}

void map_render_rgb565(map_painter_t *painter, uint16_t *buf, int w, int h, const map_tileset_t *ts,
                       double center_tx, double center_ty, double ppt)
{
    canvas_t c = {painter, buf, w, h};
    placed_t p[32];
    int      n = 0;
    for (int t = 0; t < ts->ntiles && n < 32; t++) {
        const map_tile_t *tile = &ts->tiles[t];
        double            x    = w / 2.0 + ((double)tile->tx - center_tx) * ppt;
        double            y    = h / 2.0 + ((double)tile->ty - center_ty) * ppt;
        if (x > w || y > h || x + ppt < 0 || y + ppt < 0)
            continue;
        p[n++] = (placed_t){tile, (float)x, (float)y, (float)(ppt / MAP_TILE_EXTENT)};
    }
    draw_tiles(&c, p, n);
}

void map_render_tile_data(map_painter_t *painter, uint16_t *dst, int px, const map_tile_t *tile)
{
    canvas_t c = {painter, dst, px + 1, px + 1};
    placed_t p = {tile, 0, 0, (float)px / MAP_TILE_EXTENT};
    draw_tiles(&c, &p, tile ? 1 : 0);
}

void map_render_tile(map_painter_t *painter, uint16_t *dst, int px, const map_tileset_t *ts,
                     uint32_t tx, uint32_t ty)
{
    const map_tile_t *tile = NULL;
    for (int t = 0; t < ts->ntiles; t++) {
        if (ts->tiles[t].tx == tx && ts->tiles[t].ty == ty) {
            tile = &ts->tiles[t];
            break;
        }
    }
    map_render_tile_data(painter, dst, px, tile);
}

void map_render_line(map_painter_t *painter, uint16_t *buf, int w, int h, const float *xy, int n,
                     uint16_t color, float width)
{
    canvas_t c = {painter, buf, w, h};
    if (n < 1 || !mask_begin(&c))
        return;
    const float r = width / 2, far = r + 1;
    for (int i = 0; i < n; i++) {
        const float *a = &xy[(i ? i - 1 : 0) * 2], *b = &xy[i * 2];
        if ((i == 0 && n > 1) || fmaxf(a[0], b[0]) < -far || fminf(a[0], b[0]) > (float)w + far ||
            fmaxf(a[1], b[1]) < -far || fminf(a[1], b[1]) > (float)h + far)
            continue;
        cover_line(&c, a[0], a[1], b[0], b[1], r);
    }
    paint(&c, color);
}

void map_render_polygon(map_painter_t *painter, uint16_t *buf, int w, int h, const float *xs,
                        const float *ys, int n, uint16_t color)
{
    canvas_t c = {painter, buf, w, h};
    if (!mask_begin(&c))
        return;
    n = n < MAX_POLY ? n : MAX_POLY;
    for (int i = 0; i < n; i++) {
        painter->xs[i] = (int32_t)(xs[i] * ONE);
        painter->ys[i] = (int32_t)(ys[i] * ONE);
    }
    cover_polygon(&c, n);
    paint(&c, color);
}
