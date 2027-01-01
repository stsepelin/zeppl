#include "unity.h"
#include "map_store.h"
#include <string.h>

static map_store_t *s;

// An empty ZMT0 tile padded to `len` bytes, fed in chunks of 200.
static uint8_t s_tile[1000];

static bool feed(uint32_t tx, uint32_t ty, uint16_t total, uint16_t offset)
{
    uint16_t         left = (uint16_t)(total - offset);
    map_tile_chunk_t c    = {{tx, ty}, total, offset, left < 200 ? left : 200, s_tile + offset};
    return map_store_feed(s, &c);
}

static void send(uint32_t tx, uint32_t ty)
{
    memset(s_tile, 0, sizeof(s_tile));
    memcpy(s_tile, "ZMT0", 4);
    s_tile[6]  = (uint8_t)tx;
    s_tile[7]  = (uint8_t)(tx >> 8);
    s_tile[10] = (uint8_t)ty;
    s_tile[11] = (uint8_t)(ty >> 8);
    TEST_ASSERT_TRUE(feed(tx, ty, 16, 0));
}

static void test_tile_is_there_once_complete(void)
{
    s = map_store_create();
    map_tile_t t;
    memcpy(s_tile, "ZMT0", 4);
    uint32_t g = map_store_generation(s);
    TEST_ASSERT_FALSE(feed(5, 6, 450, 0));
    TEST_ASSERT_FALSE(feed(5, 6, 450, 200));
    TEST_ASSERT_FALSE(map_store_has(s, 5, 6));
    TEST_ASSERT_FALSE(map_store_get(s, 5, 6, &t));
    TEST_ASSERT_TRUE(feed(5, 6, 450, 400));
    TEST_ASSERT_TRUE(map_store_has(s, 5, 6));
    TEST_ASSERT_EQUAL_UINT32(g + 1, map_store_generation(s));
    TEST_ASSERT_TRUE(map_store_get(s, 5, 6, &t));
    map_tile_free(&t);
}

static void test_lost_chunk_drops_the_tile(void)
{
    s = map_store_create();
    feed(5, 6, 450, 0);
    TEST_ASSERT_FALSE(feed(5, 6, 450, 400));
    TEST_ASSERT_FALSE(feed(7, 6, 450, 200));
    TEST_ASSERT_FALSE(map_store_has(s, 5, 6));
    send(5, 6);
    TEST_ASSERT_TRUE(map_store_has(s, 5, 6));
}

static void test_resent_tile_replaces_the_old_one(void)
{
    s = map_store_create();
    send(5, 6);
    send(5, 6);
    TEST_ASSERT_EQUAL_UINT32(2, map_store_generation(s));
    map_tile_t t;
    TEST_ASSERT_TRUE(map_store_get(s, 5, 6, &t));
    TEST_ASSERT_EQUAL_UINT32(5, t.tx);
    map_tile_free(&t);
}

static void test_full_store_forgets_the_furthest_tile(void)
{
    s = map_store_create();
    map_store_set_center(s, 1000, 1000);
    for (uint32_t i = 0; i < 256; i++)
        send(1000 + i, 1000);
    send(1000, 1001);
    TEST_ASSERT_TRUE(map_store_has(s, 1000, 1000));
    TEST_ASSERT_TRUE(map_store_has(s, 1000, 1001));
    TEST_ASSERT_FALSE(map_store_has(s, 1255, 1000));
    TEST_ASSERT_TRUE(map_store_has(s, 1254, 1000));
}

void RunTests(void)
{
    RUN_TEST(test_tile_is_there_once_complete);
    RUN_TEST(test_lost_chunk_drops_the_tile);
    RUN_TEST(test_resent_tile_replaces_the_old_one);
    RUN_TEST(test_full_store_forgets_the_furthest_tile);
}
