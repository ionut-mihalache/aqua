// SPDX-License-Identifier: LGPL-2.1-or-later

/**
 * Functional Test
 * Reads the queue type from argv
 * Sends a message of the maximum size the queue allows and verifies
 * it received the same message back
 */

#include "dsp.h"
#include "test-utils.h"

#include <stdint.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
    enum QType type;
    TEST_ASSERT(argc == 2 && testQType(argv[1], &type),
                "usage: %s SMB|EMB|...|GB", argv[0]);
    uint32_t payloadSize = testGetMaxPayload(type);
    uint8_t *sent = (uint8_t *)malloc(payloadSize);
    uint8_t *received = (uint8_t *)malloc(payloadSize);
    TEST_ASSERT(sent != NULL && received != NULL, "could not allocate %u bytes",
                payloadSize);
    struct TestClient client;

    uint32_t size;

    testClientConnect(&client, testServiceName(), type, 0);

    testFillPayload(sent, payloadSize, payloadSize);
    testClientSend(&client, sent, payloadSize);

    size = testClientRecv(&client, received, payloadSize);
    TEST_ASSERT(size == payloadSize, "expected %u bytes back, got %u",
                payloadSize, size);
    TEST_ASSERT(testCheckPayload(received, size, payloadSize),
                "the reply is not the message that was sent");

    testClientDisconnect(&client);

    free(received);
    free(sent);

    return AQUA_TEST_PASS;
}
