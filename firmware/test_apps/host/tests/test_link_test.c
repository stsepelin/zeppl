#include "unity.h"
#include "link_test.h"
#include <string.h>

static link_test_t s_t;
static uint8_t     s_reply[LINK_TEST_RESULT_LEN];

static link_test_result_t send(uint8_t op, size_t filler, uint32_t now_ms)
{
    uint8_t buf[256] = {LINK_TEST_TYPE, (uint8_t)(1 + filler), 0, op};
    return link_test_feed(&s_t, buf, 4 + filler, now_ms, s_reply);
}

static void test_other_messages_pass_through(void)
{
    const uint8_t media[] = {0x03, 0x01, 0x00, 0x00};
    const uint8_t runt[]  = {LINK_TEST_TYPE, 0x00, 0x00};
    TEST_ASSERT_EQUAL_INT(LINK_TEST_NOT_MINE,
                          link_test_feed(&s_t, media, sizeof(media), 0, s_reply));
    TEST_ASSERT_EQUAL_INT(LINK_TEST_NOT_MINE, link_test_feed(&s_t, runt, sizeof(runt), 0, s_reply));
}

// LinkTestCodecTest.kt decodes these exact bytes; touch one, touch both.
static void test_run_reports_totals(void)
{
    s_t.packets = 99;  // leftovers from an aborted run must not leak in
    TEST_ASSERT_EQUAL_INT(LINK_TEST_CONSUMED, send(LINK_TEST_OP_START, 0, 900));
    TEST_ASSERT_EQUAL_INT(LINK_TEST_CONSUMED, send(LINK_TEST_OP_DATA, 200, 1000));
    TEST_ASSERT_EQUAL_INT(LINK_TEST_CONSUMED, send(LINK_TEST_OP_DATA, 200, 1050));
    TEST_ASSERT_EQUAL_INT(LINK_TEST_CONSUMED, send(LINK_TEST_OP_DATA, 200, 1300));
    TEST_ASSERT_EQUAL_INT(LINK_TEST_REPLY, send(LINK_TEST_OP_END, 0, 2000));
    const uint8_t want[] = {0x42, 10, 0, 3, 0, 0x90, 0x01, 0, 0, 0x2C, 0x01, 0, 0};
    TEST_ASSERT_EQUAL_MEMORY(want, s_reply, sizeof(want));  // 3 packets, 400 B, 300 ms
}

static void test_unknown_op_is_ignored(void)
{
    send(LINK_TEST_OP_START, 0, 0);
    TEST_ASSERT_EQUAL_INT(LINK_TEST_CONSUMED, send(0x7F, 10, 5));
    TEST_ASSERT_EQUAL_UINT16(0, s_t.packets);
}

void RunTests(void)
{
    RUN_TEST(test_other_messages_pass_through);
    RUN_TEST(test_run_reports_totals);
    RUN_TEST(test_unknown_op_is_ignored);
}
