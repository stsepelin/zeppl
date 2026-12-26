#pragma once
#include <stddef.h>
#include <stdint.h>

// Phone -> cluster throughput test. The phone streams filler frames through its
// normal write queue; the cluster counts what arrives and answers with totals,
// so the figure covers the whole path (phone stack, radio, esp_hosted, NimBLE).
//
//   phone -> cluster: [0x0A][u16 LE payload_len][u8 op][filler, DATA only]
//   cluster -> phone: [0x42][u16 LE 10][u16 packets][u32 bytes][u32 elapsed_ms]
#define LINK_TEST_TYPE        0x0Au
#define LINK_TEST_RESULT_TYPE 0x42u
#define LINK_TEST_RESULT_LEN  13u

enum { LINK_TEST_OP_START = 1, LINK_TEST_OP_DATA = 2, LINK_TEST_OP_END = 3 };

typedef struct {
    uint16_t packets;  // DATA frames received
    uint32_t bytes;    // filler bytes, excluding the first frame: it only starts the clock
    uint32_t first_ms;
    uint32_t last_ms;
} link_test_t;

typedef enum {
    LINK_TEST_NOT_MINE,  // some other message, untouched
    LINK_TEST_CONSUMED,
    LINK_TEST_REPLY,  // END seen: `reply` holds the result frame
} link_test_result_t;

// Feed one received write. `reply` must hold LINK_TEST_RESULT_LEN bytes.
link_test_result_t link_test_feed(link_test_t *t, const uint8_t *buf, size_t len, uint32_t now_ms,
                                  uint8_t *reply);
