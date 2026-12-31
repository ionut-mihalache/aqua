// SPDX-License-Identifier: LGPL-2.1-or-later

/**
 * Functional Test
 * Sends messages with different seeds.
 * Checks if it receives them in the same order.
 */

#include "dsp.h"
#include "test-utils.h"

#include <stdint.h>

// All messages are sent before any reply is read, so they must fit in the
// call queue. With more, the client and the service wait for each other.
#define MESSAGE_ORDER_TEST_NUM_MESSAGES SMB_Q_MAX_SIZE

// messages can be small, as for this test only the order matters
#define MESSAGE_ORDER_TEST_PAYLOAD_SIZE 64

int main(void) {
    static uint8_t sent[MESSAGE_ORDER_TEST_PAYLOAD_SIZE];
    static uint8_t received[MESSAGE_ORDER_TEST_PAYLOAD_SIZE];
    struct TestClient client;
    uint32_t size;

    testClientConnect(&client, testServiceName(), SMBQ, 0);

    for (uint32_t i = 0; i < MESSAGE_ORDER_TEST_NUM_MESSAGES; ++i) {
        testFillPayload(sent, MESSAGE_ORDER_TEST_PAYLOAD_SIZE, i);
        testClientSend(&client, sent, MESSAGE_ORDER_TEST_PAYLOAD_SIZE);
    }

    for (uint32_t i = 0; i < MESSAGE_ORDER_TEST_NUM_MESSAGES; ++i) {
        size = testClientRecv(&client, received, sizeof(received));
        TEST_ASSERT(size == MESSAGE_ORDER_TEST_PAYLOAD_SIZE,
                    "expected %u bytes back, got %u",
                    MESSAGE_ORDER_TEST_PAYLOAD_SIZE, size);
        TEST_ASSERT(testCheckPayload(received, size, i),
                    "the reply is not the message that was sent");
    }

    testClientDisconnect(&client);

    return AQUA_TEST_PASS;
}
