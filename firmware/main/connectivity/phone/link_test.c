#include "link_test.h"

#include <string.h>

#define HEADER_LEN 4  // type + u16 payload_len + op

static void wr_le(uint8_t *p, uint32_t v, int n)
{
    for (int i = 0; i < n; i++)
        p[i] = (uint8_t)(v >> (8 * i));
}

link_test_result_t link_test_feed(link_test_t *t, const uint8_t *buf, size_t len, uint32_t now_ms,
                                  uint8_t *reply)
{
    if (len < HEADER_LEN || buf[0] != LINK_TEST_TYPE)
        return LINK_TEST_NOT_MINE;

    switch (buf[3]) {
    case LINK_TEST_OP_START:
        memset(t, 0, sizeof(*t));
        return LINK_TEST_CONSUMED;
    case LINK_TEST_OP_DATA:
        if (t->packets == 0)
            t->first_ms = now_ms;
        else
            t->bytes += (uint32_t)(len - HEADER_LEN);
        t->last_ms = now_ms;
        t->packets++;
        return LINK_TEST_CONSUMED;
    case LINK_TEST_OP_END:
        reply[0] = LINK_TEST_RESULT_TYPE;
        wr_le(reply + 1, LINK_TEST_RESULT_LEN - 3, 2);
        wr_le(reply + 3, t->packets, 2);
        wr_le(reply + 5, t->bytes, 4);
        wr_le(reply + 9, t->last_ms - t->first_ms, 4);
        return LINK_TEST_REPLY;
    default:
        return LINK_TEST_CONSUMED;
    }
}
