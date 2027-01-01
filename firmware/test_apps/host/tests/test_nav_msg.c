#include "nav_msg.h"
#include "unity.h"

#include <string.h>

// Same bytes as NavCodecTest.kt.
static const uint8_t ROUTE[]    = {0x0C, 0x15, 0x00, 0x07, 0x05, 0x00, 0x02, 0x00,
                                   0x00, 0x80, 0x19, 0x09, 0x00, 0x20, 0xB2, 0x04,
                                   0x0A, 0x00, 0xEC, 0xFF, 0x00, 0x80, 0xFF, 0x7F};
static const uint8_t GUIDANCE[] = {0x0D, 0x1A, 0x00, 0x01, 0x09, 0x02, 0x07, 0x03, 0x00, 0xF0,
                                   0x00, 0x00, 0x00, 0x70, 0x30, 0x00, 0x00, 0x6A, 0x04, 0x00,
                                   0x00, 0x62, 0x04, 0x05, 'P',  0xC3, 0xA4, 'r',  'n'};

static void test_route(void)
{
    nav_route_chunk_t c;
    TEST_ASSERT_TRUE(nav_route_parse(ROUTE, sizeof(ROUTE), &c));
    TEST_ASSERT_EQUAL_UINT8(7, c.id);
    TEST_ASSERT_EQUAL_UINT16(5, c.total);
    TEST_ASSERT_EQUAL_UINT16(2, c.offset);
    TEST_ASSERT_EQUAL_INT(3, c.n);
    TEST_ASSERT_EQUAL_INT32(152666112, c.pt[0].x);
    TEST_ASSERT_EQUAL_INT32(78782464, c.pt[0].y);
    TEST_ASSERT_EQUAL_INT32(152666122, c.pt[1].x);
    TEST_ASSERT_EQUAL_INT32(78782444, c.pt[1].y);
    TEST_ASSERT_EQUAL_INT32(152666122 - 32768, c.pt[2].x);
    TEST_ASSERT_EQUAL_INT32(78782444 + 32767, c.pt[2].y);
}

static void bad_route(size_t at, uint8_t value, size_t len)
{
    uint8_t           b[sizeof(ROUTE)];
    nav_route_chunk_t c;
    memcpy(b, ROUTE, sizeof(b));
    b[at] = value;
    TEST_ASSERT_FALSE(nav_route_parse(b, len, &c));
}

static void test_bad_routes(void)
{
    bad_route(0, 0x0D, sizeof(ROUTE));
    bad_route(1, 0x14, sizeof(ROUTE));      // length doesn't match
    bad_route(1, 0x0C, 15);                 // no point
    bad_route(1, 0x14, sizeof(ROUTE) - 1);  // half a point
    bad_route(4, 0x04, sizeof(ROUTE));      // runs past the end
    bad_route(5, 0x10, sizeof(ROUTE));      // longer than the cluster keeps

    uint8_t           b[16 + NAV_CHUNK_MAX * 4] = {NAV_ROUTE_TYPE, 13 & 0xFF, 1, 0, 0, 1};
    nav_route_chunk_t c;
    TEST_ASSERT_FALSE(nav_route_parse(b, sizeof(b), &c));  // one point too many
}

static void test_guidance(void)
{
    nav_guidance_t g;
    TEST_ASSERT_TRUE(nav_guidance_parse(GUIDANCE, sizeof(GUIDANCE), &g));
    TEST_ASSERT_EQUAL_INT(NAV_ON, g.state);
    TEST_ASSERT_EQUAL_INT(NAV_ROUNDABOUT, g.maneuver);
    TEST_ASSERT_EQUAL_UINT8(2, g.exit);
    TEST_ASSERT_EQUAL_UINT8(7, g.route_id);
    TEST_ASSERT_EQUAL_UINT16(3, g.passed);
    TEST_ASSERT_EQUAL_UINT32(240, g.turn_m);
    TEST_ASSERT_EQUAL_UINT32(12400, g.left_m);
    TEST_ASSERT_EQUAL_UINT32(1130, g.left_s);
    TEST_ASSERT_EQUAL_UINT16(18 * 60 + 42, g.eta_min);
    TEST_ASSERT_EQUAL_STRING("P\xC3\xA4rn", g.street);
}

static void test_bad_guidance(void)
{
    uint8_t        b[24 + NAV_STREET_MAX];
    nav_guidance_t g;
    memcpy(b, GUIDANCE, sizeof(GUIDANCE));
    TEST_ASSERT_FALSE(nav_guidance_parse(b, 20, &g));
    b[3] = NAV_STATE_LAST;
    TEST_ASSERT_FALSE(nav_guidance_parse(b, sizeof(GUIDANCE), &g));
    b[3]  = NAV_ON;
    b[23] = 4;
    TEST_ASSERT_FALSE(nav_guidance_parse(b, sizeof(GUIDANCE), &g));
    b[23] = 5;
    b[4]  = 200;  // from a newer phone: show something rather than nothing
    TEST_ASSERT_TRUE(nav_guidance_parse(b, sizeof(GUIDANCE), &g));
    TEST_ASSERT_EQUAL_INT(NAV_STRAIGHT, g.maneuver);
    b[1]  = sizeof(b) - 3;
    b[23] = NAV_STREET_MAX;
    TEST_ASSERT_FALSE(nav_guidance_parse(b, sizeof(b), &g));
}

static void check(uint32_t m, bool miles, const char *want)
{
    char buf[16];
    nav_format_distance(m, miles, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_STRING(want, buf);
}

static void test_distances(void)
{
    check(4, false, "0 m");
    check(238, false, "240 m");
    check(270, false, "250 m");
    check(974, false, "950 m");
    check(980, false, "0.9 km");
    check(1260, false, "1.2 km");
    check(12400, false, "12 km");
    check(70, true, "230 ft");
    check(210, true, "700 ft");
    check(2000, true, "1.2 mi");
    check(40000, true, "24 mi");
}

void RunTests(void)
{
    RUN_TEST(test_route);
    RUN_TEST(test_bad_routes);
    RUN_TEST(test_guidance);
    RUN_TEST(test_bad_guidance);
    RUN_TEST(test_distances);
}
