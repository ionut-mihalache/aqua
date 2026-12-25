// SPDX-License-Identifier: LGPL-2.1-or-later

/**
 * Functional Test
 * Sends payloads of different sizes to the echo service and then verifies
 * the integrity of the replies.
 */

#include "dsp.h"
#include "test-utils.h"

#include <stdint.h>

static const uint32_t s_Sizes[] = {
    1,                  // smallest real message
    3,     7,           // not a multiple of 4 or 8 (alignment)
    1000,               // ordinary size
    4087,  4088,  4089, // message + 8-byte header around one page
    4095,  4096,  4097, // payload around one page
    65535, 65536,       // one below the SMB maximum, and the maximum
};

#define PAYLOAD_TEST_NUM_SIZES (sizeof(s_Sizes) / sizeof(s_Sizes[0]))
#define PAYLOAD_TEST_MAX_PAYLOAD 65536

int main(void) {
    static uint8_t sent[PAYLOAD_TEST_MAX_PAYLOAD];
    static uint8_t received[PAYLOAD_TEST_MAX_PAYLOAD];
    struct TestClient client;
    uint32_t size;

    testClientConnect(&client, testServiceName(), SMBQ, 0);

    for (uint32_t i = 0; i < PAYLOAD_TEST_NUM_SIZES; ++i) {
        uint32_t payloadSize = s_Sizes[i];
        TEST_ASSERT(payloadSize <= PAYLOAD_TEST_MAX_PAYLOAD,
                    "payload size %u exceeds maximum allowed %u", payloadSize,
                    PAYLOAD_TEST_MAX_PAYLOAD);

        testFillPayload(sent, payloadSize, payloadSize);
        testClientSend(&client, sent, payloadSize);

        size = testClientRecv(&client, received, sizeof(received));
        TEST_ASSERT(size == payloadSize, "expected %u bytes back, got %u",
                    payloadSize, size);
        TEST_ASSERT(testCheckPayload(received, size, payloadSize),
                    "the reply is not the message that was sent");
    }

    testClientDisconnect(&client);

    return AQUA_TEST_PASS;
}
