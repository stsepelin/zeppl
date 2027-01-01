#include "unity.h"
#include "map_tile_msg.h"
#include <string.h>

// MapTileCodecTest.kt produces these exact bytes; touch one, touch both.
static const uint8_t CHUNK[] = {0x0B, 15, 0, 16, 0x94, 0x91, 0, 0, 0x22,
                                0x4B, 0,  0, 4,  0x01, 200,  0, 7, 8};

static void test_chunk_matches_the_kotlin_fixture(void)
{
    map_tile_chunk_t c;
    TEST_ASSERT_TRUE(map_tile_chunk_parse(CHUNK, sizeof(CHUNK), &c));
    TEST_ASSERT_EQUAL_UINT32(37268, c.id.tx);
    TEST_ASSERT_EQUAL_UINT32(19234, c.id.ty);
    TEST_ASSERT_EQUAL_UINT16(260, c.total);
    TEST_ASSERT_EQUAL_UINT16(200, c.offset);
    TEST_ASSERT_EQUAL_UINT16(2, c.len);
    TEST_ASSERT_EQUAL_UINT8(7, c.data[0]);
}

static bool parses_with(int index, uint8_t value)
{
    uint8_t          b[sizeof(CHUNK)];
    map_tile_chunk_t c;
    memcpy(b, CHUNK, sizeof(b));
    b[index] = value;
    return map_tile_chunk_parse(b, sizeof(b), &c);
}

static void test_malformed_chunks_are_rejected(void)
{
    map_tile_chunk_t c;
    TEST_ASSERT_FALSE(map_tile_chunk_parse(CHUNK, 16, &c));  // header only
    TEST_ASSERT_FALSE(parses_with(0, 0x05));                 // another message
    TEST_ASSERT_FALSE(parses_with(1, 14));                   // length does not match
    TEST_ASSERT_FALSE(parses_with(3, 15));                   // wrong zoom
    TEST_ASSERT_FALSE(parses_with(13, 0xFF));                // larger than a tile may be
    TEST_ASSERT_FALSE(parses_with(13, 0));                   // data past the end
}

static void test_request_bytes(void)
{
    const map_tile_id_t ids[]  = {{37268, 19234}, {1, 2}};
    const uint8_t       want[] = {0x43, 18, 0, 16, 2, 0x94, 0x91, 0, 0, 0x22, 0x4B,
                                  0,    0,  1, 0,  0, 0,    2,    0, 0, 0};
    uint8_t             out[MAP_TILE_REQUEST_LEN];
    TEST_ASSERT_EQUAL_size_t(sizeof(want), map_tile_request_encode(ids, 2, out));
    TEST_ASSERT_EQUAL_MEMORY(want, out, sizeof(want));
    TEST_ASSERT_EQUAL_size_t(0, map_tile_request_encode(ids, 0, out));
    TEST_ASSERT_EQUAL_size_t(0, map_tile_request_encode(ids, MAP_TILE_REQUEST_MAX + 1, out));
}

static map_tile_id_t s_have[400];
static int           s_nhave;

static bool have(void *ctx, map_tile_id_t id)
{
    (void)ctx;
    for (int i = 0; i < s_nhave; i++)
        if (s_have[i].tx == id.tx && s_have[i].ty == id.ty)
            return true;
    return false;
}

static void test_nearest_missing_tiles_come_first(void)
{
    map_tile_id_t out[MAP_TILE_REQUEST_MAX];
    s_nhave = 0;
    TEST_ASSERT_EQUAL_INT(MAP_TILE_REQUEST_MAX,
                          map_tile_request_plan(100.5, 200.5, -1, have, NULL, out));
    TEST_ASSERT_EQUAL_UINT32(100, out[0].tx);
    TEST_ASSERT_EQUAL_UINT32(200, out[0].ty);
    int prev = 0;
    for (int i = 0; i < MAP_TILE_REQUEST_MAX; i++) {
        int dx = (int)out[i].tx - 100, dy = (int)out[i].ty - 200, d = dx * dx + dy * dy;
        TEST_ASSERT_GREATER_OR_EQUAL_INT(prev, d);
        prev = d;
    }
    s_have[s_nhave++] = out[0];
    map_tile_request_plan(100.5, 200.5, -1, have, NULL, out);
    TEST_ASSERT_FALSE(out[0].tx == 100 && out[0].ty == 200);
}

static void test_known_heading_looks_ahead(void)
{
    map_tile_id_t out[MAP_TILE_REQUEST_MAX];
    s_nhave = 0;
    map_tile_request_plan(100.5, 200.5, 90, have, NULL, out);  // east
    TEST_ASSERT_TRUE(out[0].tx > 100);
    map_tile_request_plan(100.5, 200.5, 0, have, NULL, out);  // north
    TEST_ASSERT_TRUE(out[0].ty < 200);
}

static void test_center_and_reach_match_the_plan(void)
{
    map_tile_id_t c = map_tile_request_center(100.5, 200.5, -1);
    TEST_ASSERT_EQUAL_UINT32(100, c.tx);
    TEST_ASSERT_EQUAL_UINT32(200, c.ty);
    c = map_tile_request_center(100.5, 200.5, 90);
    TEST_ASSERT_EQUAL_UINT32(102, c.tx);
    TEST_ASSERT_EQUAL_UINT32(200, c.ty);
    c = map_tile_request_center(0.5, 0.5, 0);
    TEST_ASSERT_EQUAL_UINT32(0, c.ty);

    c = (map_tile_id_t){100, 200};
    TEST_ASSERT_TRUE(map_tile_in_reach(c, (map_tile_id_t){94, 206}));
    TEST_ASSERT_FALSE(map_tile_in_reach(c, (map_tile_id_t){93, 200}));
    TEST_ASSERT_FALSE(map_tile_in_reach(c, (map_tile_id_t){107, 200}));
    TEST_ASSERT_FALSE(map_tile_in_reach(c, (map_tile_id_t){100, 193}));
    TEST_ASSERT_FALSE(map_tile_in_reach(c, (map_tile_id_t){100, 207}));
}

static void test_everything_in_reach_is_eventually_here(void)
{
    map_tile_id_t out[MAP_TILE_REQUEST_MAX];
    int           n, rounds = 0;
    s_nhave = 0;
    while ((n = map_tile_request_plan(100.5, 200.5, -1, have, NULL, out)) > 0) {
        memcpy(&s_have[s_nhave], out, (size_t)n * sizeof(out[0]));
        s_nhave += n;
        rounds++;
    }
    TEST_ASSERT_EQUAL_INT(13 * 13, s_nhave);
    TEST_ASSERT_EQUAL_INT(11, rounds);
}

static void test_world_edges_are_not_requested(void)
{
    map_tile_id_t out[MAP_TILE_REQUEST_MAX];
    s_nhave = 0;
    TEST_ASSERT_EQUAL_INT(MAP_TILE_REQUEST_MAX,
                          map_tile_request_plan(0.5, 0.5, -1, have, NULL, out));
    int n = map_tile_request_plan(65535.5, 65535.5, -1, have, NULL, out);
    for (int i = 0; i < n; i++)
        TEST_ASSERT_TRUE(out[i].tx < 65536 && out[i].ty < 65536);
}

void RunTests(void)
{
    RUN_TEST(test_chunk_matches_the_kotlin_fixture);
    RUN_TEST(test_malformed_chunks_are_rejected);
    RUN_TEST(test_request_bytes);
    RUN_TEST(test_nearest_missing_tiles_come_first);
    RUN_TEST(test_known_heading_looks_ahead);
    RUN_TEST(test_center_and_reach_match_the_plan);
    RUN_TEST(test_everything_in_reach_is_eventually_here);
    RUN_TEST(test_world_edges_are_not_requested);
}
