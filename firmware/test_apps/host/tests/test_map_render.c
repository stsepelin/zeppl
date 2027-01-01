#include "map_render.h"
#include "map_style.h"
#include "unity.h"

#define PX   64
#define SIDE (PX + 1)

static uint16_t       s_px[SIDE * SIDE];
static map_painter_t *s_painter;

static uint16_t at(int x, int y)
{
    return s_px[y * SIDE + x];
}

static void draw(const map_feature_t *f, int n)
{
    map_tile_t tile = {.nfeat = n, .feats = (map_feature_t *)f};
    if (!s_painter)
        s_painter = map_painter_create();
    map_render_tile_data(s_painter, s_px, PX, &tile);
}

static void test_no_tile_is_background(void)
{
    s_painter = map_painter_create();
    map_render_tile_data(s_painter, s_px, PX, NULL);
    for (int i = 0; i < SIDE * SIDE; i++)
        TEST_ASSERT_EQUAL_HEX16(MAP_BG565, s_px[i]);
}

// Two areas that meet along a slanted line: nothing shows through between them, and
// both reach the last row and column.
static void test_neighbouring_areas_leave_no_seam(void)
{
    static const int16_t left[]  = {0, 0, 1000, 0, 3000, 4096, 0, 4096};
    static const int16_t right[] = {1000, 0, 4096, 0, 4096, 4096, 3000, 4096};
    const map_feature_t  f[]     = {{.type = 1, .style = MAP_STYLE_WATER, .npts = 4, .xy = left},
                                    {.type = 1, .style = MAP_STYLE_WATER, .npts = 4, .xy = right}};
    draw(f, 2);
    for (int y = 0; y < PX; y++)
        for (int x = 0; x < SIDE; x++)
            TEST_ASSERT_EQUAL_HEX16(map_style(MAP_STYLE_WATER).color, at(x, y));
}

// A hole joined to its outer ring by a bridge walked both ways, as the phone sends it.
static void test_an_island_stays_dry(void)
{
    static const int16_t ring[] = {0,    0,    4096, 0,    4096, 4096, 0,    4096, 0,    0,
                                   1024, 1024, 1024, 3072, 3072, 3072, 3072, 1024, 1024, 1024};
    const map_feature_t  f      = {.type = 1, .style = MAP_STYLE_WATER, .npts = 10, .xy = ring};
    draw(&f, 1);
    const uint16_t water = map_style(MAP_STYLE_WATER).color;
    TEST_ASSERT_EQUAL_HEX16(MAP_BG565, at(32, 32));
    TEST_ASSERT_EQUAL_HEX16(MAP_BG565, at(17, 17));
    TEST_ASSERT_EQUAL_HEX16(water, at(8, 8));
    TEST_ASSERT_EQUAL_HEX16(water, at(8, 32));
    TEST_ASSERT_EQUAL_HEX16(water, at(56, 32));
}

// A road bent in the middle is as wide as asked, and the joint shows no blob.
static void test_a_road_has_its_width(void)
{
    static const int16_t road[] = {-128, 2048, 2048, 2048, 4224, 2048};
    const map_feature_t  f      = {.type = 0, .style = MAP_STYLE_MINOR, .npts = 3, .xy = road};
    draw(&f, 1);
    for (int y = 0; y < SIDE; y++)
        for (int x = 1; x < SIDE; x++)
            TEST_ASSERT_EQUAL_HEX16(at(0, y), at(x, y));
    TEST_ASSERT_EQUAL_HEX16(MAP_BG565, at(0, 30));
    TEST_ASSERT_NOT_EQUAL_HEX16(MAP_BG565, at(0, 31));
    TEST_ASSERT_NOT_EQUAL_HEX16(MAP_BG565, at(0, 32));
    TEST_ASSERT_EQUAL_HEX16(MAP_BG565, at(0, 33));
}

// Shapes that stick out on every side must stay inside the buffer.
static void test_clips_at_every_edge(void)
{
    static uint16_t    buf[20 * 12 + 2];
    static const float xy[] = {-50, -50, 90, 70, -40, 6, 60, 6};
    static const float xs[] = {-30, 50, 50, -30}, ys[] = {-30, -30, 50, 50};
    buf[0] = buf[20 * 12 + 1] = 0xBEEF;
    map_painter_t *p          = map_painter_create();
    map_render_line(p, buf + 1, 20, 12, xy, 4, 0x1234, 5);
    TEST_ASSERT_EQUAL_HEX16(0x1234, buf[1 + 6 * 20 + 10]);
    map_render_polygon(p, buf + 1, 20, 12, xs, ys, 4, 0x4321);
    for (int i = 1; i <= 20 * 12; i++)
        TEST_ASSERT_EQUAL_HEX16(0x4321, buf[i]);
    TEST_ASSERT_EQUAL_HEX16(0xBEEF, buf[0]);
    TEST_ASSERT_EQUAL_HEX16(0xBEEF, buf[20 * 12 + 1]);
}

void RunTests(void)
{
    RUN_TEST(test_no_tile_is_background);
    RUN_TEST(test_neighbouring_areas_leave_no_seam);
    RUN_TEST(test_an_island_stays_dry);
    RUN_TEST(test_a_road_has_its_width);
    RUN_TEST(test_clips_at_every_edge);
}
