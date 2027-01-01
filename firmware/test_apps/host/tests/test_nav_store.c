#include "nav_store.h"
#include "unity.h"

static nav_point_t s_pt[NAV_ROUTE_MAX];

// One-point chunks are enough to exercise the reassembly.
static bool send(uint8_t id, uint16_t total, uint16_t offset, uint8_t x)
{
    uint8_t b[16] = {
        NAV_ROUTE_TYPE,         13, 0, id, (uint8_t)total, (uint8_t)(total >> 8), (uint8_t)offset,
        (uint8_t)(offset >> 8), x};
    return nav_store_feed(b, sizeof(b));
}

static void test_before_init(void)
{
    uint32_t       gen = 0;
    int            n;
    uint8_t        id;
    nav_guidance_t g;
    TEST_ASSERT_TRUE(send(1, 1, 0, 1));
    TEST_ASSERT_FALSE(nav_store_route(s_pt, &n, &id, &gen));
    nav_store_guidance(&g);
    nav_store_clear();
    TEST_ASSERT_EQUAL_INT(NAV_OFF, g.state);
    TEST_ASSERT_TRUE(nav_store_init());
    TEST_ASSERT_TRUE(nav_store_init());
}

static void test_route_arrives_whole(void)
{
    uint32_t gen = 0;
    int      n   = 0;
    uint8_t  id  = 0;
    send(1, 2, 0, 10);
    TEST_ASSERT_FALSE(nav_store_route(s_pt, &n, &id, &gen));
    send(1, 2, 1, 11);
    TEST_ASSERT_TRUE(nav_store_route(s_pt, &n, &id, &gen));
    TEST_ASSERT_EQUAL_INT(2, n);
    TEST_ASSERT_EQUAL_UINT8(1, id);
    TEST_ASSERT_EQUAL_INT32(11, s_pt[1].x);
    TEST_ASSERT_FALSE(nav_store_route(s_pt, &n, &id, &gen));
}

static void test_gap_keeps_the_old_route(void)
{
    uint32_t gen = 0;
    int      n;
    uint8_t  id;
    nav_store_route(s_pt, &n, &id, &gen);
    send(2, 3, 0, 20);
    send(2, 3, 2, 22);
    send(3, 3, 1, 31);  // and a chunk of a route whose start was lost
    send(3, 3, 2, 32);
    TEST_ASSERT_FALSE(nav_store_route(s_pt, &n, &id, &gen));
    TEST_ASSERT_EQUAL_UINT8(1, id);
}

static void test_guidance(void)
{
    uint8_t        b[24] = {NAV_GUIDANCE_TYPE, 21, 0, NAV_ON, NAV_LEFT};
    nav_guidance_t g;
    TEST_ASSERT_TRUE(nav_store_feed(b, sizeof(b)));
    nav_store_guidance(&g);
    TEST_ASSERT_EQUAL_INT(NAV_LEFT, g.maneuver);
    b[3] = 99;
    TEST_ASSERT_TRUE(nav_store_feed(b, sizeof(b)));  // bad, but still ours
    nav_store_guidance(&g);
    TEST_ASSERT_EQUAL_INT(NAV_ON, g.state);
    nav_store_clear();
    nav_store_guidance(&g);
    TEST_ASSERT_EQUAL_INT(NAV_OFF, g.state);
}

static void test_leaves_the_rest_alone(void)
{
    uint8_t b[] = {0x0B, 0, 0};
    TEST_ASSERT_FALSE(nav_store_feed(b, sizeof(b)));
    TEST_ASSERT_FALSE(nav_store_feed(b, 0));
}

void RunTests(void)
{
    RUN_TEST(test_before_init);
    RUN_TEST(test_route_arrives_whole);
    RUN_TEST(test_gap_keeps_the_old_route);
    RUN_TEST(test_guidance);
    RUN_TEST(test_leaves_the_rest_alone);
}
