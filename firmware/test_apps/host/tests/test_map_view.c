#include "map_view.h"
#include "unity.h"

#include <math.h>

#define TX 37271.5
#define TY 19234.5  // Tallinn

static map_fix_t fix(double dx_m, double dy_m, float heading, float speed)
{
    double m = map_tile_metres(TY);
    return (map_fix_t){TX + dx_m / m, TY + dy_m / m, heading, speed};
}

static double metres_east(const map_fix_t *p)
{
    return (p->tx - TX) * map_tile_metres(TY);
}

static double metres_south(const map_fix_t *p)
{
    return (p->ty - TY) * map_tile_metres(TY);
}

static void test_tile_metres(void)
{
    TEST_ASSERT_FLOAT_WITHIN(1.0f, 611.5f, map_tile_metres(32768.0));  // equator
    TEST_ASSERT_FLOAT_WITHIN(1.0f, 311.0f, map_tile_metres(TY));       // 59.4 N
}

static void test_nothing_before_the_first_fix(void)
{
    map_motion_t m = {0};
    map_fix_t    p;
    map_motion_at(&m, 5000, &p);
    TEST_ASSERT_TRUE(p.tx == 0.0);
}

static void test_carries_on_between_fixes(void)
{
    map_motion_t m = {0};
    map_fix_t    f = fix(0, 0, 90.0f, 20.0f), p;
    map_motion_fix(&m, &f, 1000);
    map_motion_at(&m, 1500, &p);
    TEST_ASSERT_FLOAT_WITHIN(0.05, 10.0, metres_east(&p));
    TEST_ASSERT_FLOAT_WITHIN(0.05, 0.0, metres_south(&p));
    map_motion_at(&m, 60000, &p);  // the fixes stopped: so does the view
    TEST_ASSERT_FLOAT_WITHIN(0.1, 50.0, metres_east(&p));
}

// A steady ride with fixes a little off must never jump, only drift back.
static void test_no_jump_when_a_fix_lands(void)
{
    map_motion_t m    = {0};
    map_fix_t    last = {0};
    for (int ms = 0; ms < 10000; ms += 33) {
        static int next;
        if (ms >= next) {
            double    s = next / 1000.0 * 25.0;
            map_fix_t f = fix(s + (next / 1000 % 2 ? 4.0 : -4.0), 0, next ? 90.0f : 88.0f, 25.0f);
            map_motion_fix(&m, &f, (uint32_t)ms);
            next += 1000;
        }
        map_fix_t p;
        map_motion_at(&m, (uint32_t)ms, &p);
        if (ms > 0) {
            double step = metres_east(&p) - metres_east(&last);
            TEST_ASSERT_TRUE_MESSAGE(step > 0.0 && step < 1.6, "view jumped");  // 0.8 m a frame
        }
        last = p;
    }
}

static void test_follows_a_bend(void)
{
    map_motion_t m = {0};
    map_fix_t    a = fix(0, 0, 350.0f, 10.0f), b = fix(0, -10, 10.0f, 10.0f), p;
    map_motion_fix(&m, &a, 1000);
    map_motion_fix(&m, &b, 2000);  // 20 deg/s, across north
    map_motion_at(&m, 7000, &p);   // long after the heading error faded
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 60.0f, p.heading_deg);
    map_motion_at(&m, 2000, &p);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 350.0f, p.heading_deg);  // starts from where it was

    map_fix_t c = fix(0, -20, 200.0f, 10.0f);
    map_motion_fix(&m, &c, 3000);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, -45.0f, m.turn_dps);  // capped, the short way round
    map_fix_t d = fix(0, -20, 210.0f, 1.0f);
    map_motion_fix(&m, &d, 4000);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, m.turn_dps);  // crawling: the course is noise
    map_fix_t e = fix(0, -20, 220.0f, 10.0f);
    map_motion_fix(&m, &e, 4000);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, m.turn_dps);  // no time passed
    map_motion_fix(&m, &b, 9000);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, m.turn_dps);  // too long ago to tell
}

static void test_keeps_the_heading_at_a_stop(void)
{
    map_motion_t m = {0};
    map_fix_t    a = fix(0, 0, 120.0f, 10.0f), stop = fix(5, 0, -1.0f, 0.0f), p;
    map_motion_fix(&m, &a, 1000);
    map_motion_fix(&m, &stop, 2000);
    map_motion_at(&m, 8000, &p);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 120.0f, p.heading_deg);
    TEST_ASSERT_FLOAT_WITHIN(0.1, 5.0, metres_east(&p));
}

static void test_heading_unknown_until_moving(void)
{
    map_motion_t m = {0};
    map_fix_t    a = fix(0, 0, -1.0f, 0.0f), b = fix(1, 0, 45.0f, 5.0f), p;
    map_motion_fix(&m, &a, 1000);
    map_motion_fix(&m, &a, 2000);
    map_motion_at(&m, 2500, &p);
    TEST_ASSERT_TRUE(p.heading_deg < 0.0f);
    map_motion_fix(&m, &b, 3000);
    map_motion_at(&m, 3000, &p);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 45.0f, p.heading_deg);
}

static void test_goes_straight_to_a_far_fix(void)
{
    map_motion_t m = {0};
    map_fix_t    a = fix(0, 0, 0.0f, 0.0f), b = fix(5000, 0, 0.0f, 0.0f), p;
    map_motion_fix(&m, &a, 1000);
    map_motion_fix(&m, &b, 2000);
    map_motion_at(&m, 2000, &p);
    TEST_ASSERT_FLOAT_WITHIN(0.5, 5000.0, metres_east(&p));
}

static void test_zoom_follows_speed(void)
{
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.2f, map_zoom_target(0.0f, -1.0f, 311, 340, 230));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, MAP_ZOOM_MIN, map_zoom_target(40.0f, -1.0f, 311, 340, 230));
    float mid = map_zoom_target(20.0f, 5000.0f, 311, 340, 230);  // a turn, but far off
    TEST_ASSERT_TRUE(mid > MAP_ZOOM_MIN && mid < 1.2f);
}

static void test_zoom_closes_in_on_a_turn(void)
{
    float last = 0.0f;
    for (float turn = 300.0f; turn >= 0.0f; turn -= 10.0f) {
        float z = map_zoom_target(25.0f, turn, 311, 340, 230);
        TEST_ASSERT_TRUE(z >= last && z <= MAP_ZOOM_MAX);
        last = z;
    }
    TEST_ASSERT_FLOAT_WITHIN(0.01f, MAP_ZOOM_MAX, last);
}

static void test_zoom_eases(void)
{
    float z = map_zoom_ease(1.0f, 1.5f, 33);
    TEST_ASSERT_TRUE(z > 1.0f && z < 1.05f);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.5f, map_zoom_ease(1.0f, 1.5f, 10000));
}

void RunTests(void)
{
    RUN_TEST(test_tile_metres);
    RUN_TEST(test_nothing_before_the_first_fix);
    RUN_TEST(test_carries_on_between_fixes);
    RUN_TEST(test_no_jump_when_a_fix_lands);
    RUN_TEST(test_follows_a_bend);
    RUN_TEST(test_keeps_the_heading_at_a_stop);
    RUN_TEST(test_heading_unknown_until_moving);
    RUN_TEST(test_goes_straight_to_a_far_fix);
    RUN_TEST(test_zoom_follows_speed);
    RUN_TEST(test_zoom_closes_in_on_a_turn);
    RUN_TEST(test_zoom_eases);
}
