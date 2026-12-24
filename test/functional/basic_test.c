// SPDX-License-Identifier: LGPL-2.1-or-later

/**
 * Basic test of the echo service.
 * Sends one message to the service and checks that the reply is the same
 * message.
 */

#include "dsp.h"
#include "test-utils.h"

#include <stdint.h>

#define BASIC_TEST_PAYLOAD_SIZE ((uint32_t)1024)
#define BASIC_TEST_SEED ((uint32_t)42)

int main(void) {
    static uint8_t sent[BASIC_TEST_PAYLOAD_SIZE];
    static uint8_t received[BASIC_TEST_PAYLOAD_SIZE];
    struct TestClient client;
    uint32_t size;

    testClientConnect(&client, testServiceName(), SMBQ, 0);

    testFillPayload(sent, BASIC_TEST_PAYLOAD_SIZE, BASIC_TEST_SEED);
    testClientSend(&client, sent, BASIC_TEST_PAYLOAD_SIZE);

    size = testClientRecv(&client, received, sizeof(received));
    TEST_ASSERT(size == BASIC_TEST_PAYLOAD_SIZE,
                "expected %u bytes back, got %u", BASIC_TEST_PAYLOAD_SIZE,
                size);
    TEST_ASSERT(testCheckPayload(received, size, BASIC_TEST_SEED),
                "the reply is not the message that was sent");

    testClientDisconnect(&client);

    return AQUA_TEST_PASS;
}
