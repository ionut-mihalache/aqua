// SPDX-License-Identifier: LGPL-2.1-or-later

/**
 * Functional Test
 * Connects multiple clients at the same time.
 * Checks if each client receives the reply to its own message.
 */

#include "dsp.h"
#include "test-utils.h"

#include <stdint.h>

// a process can have at most 8 clients (CLIENT_INFO_MAX in client-info.c)
#define MULTIPLE_CLIENTS_TEST_NUM_CLIENTS 8
#define MULTIPLE_CLIENTS_TEST_PAYLOAD_SIZE 1024

int main(void) {
    static uint8_t sent[MULTIPLE_CLIENTS_TEST_PAYLOAD_SIZE];
    static uint8_t received[MULTIPLE_CLIENTS_TEST_PAYLOAD_SIZE];
    struct TestClient clients[MULTIPLE_CLIENTS_TEST_NUM_CLIENTS];
    uint32_t size;

    for (uint32_t i = 0; i < MULTIPLE_CLIENTS_TEST_NUM_CLIENTS; ++i) {
        testClientConnect(&clients[i], testServiceName(), SMBQ, i);
    }

    for (uint32_t i = 0; i < MULTIPLE_CLIENTS_TEST_NUM_CLIENTS; ++i) {
        fprintf(stderr, "client %u: waiting for the reply\n", i);

        testFillPayload(sent, sizeof(sent), i);
        testClientSend(&clients[i], sent, sizeof(sent));

        size = testClientRecv(&clients[i], received, sizeof(received));
        TEST_ASSERT(size == sizeof(sent), "expected %zu bytes back, got %u",
                    sizeof(sent), size);
        TEST_ASSERT(testCheckPayload(received, size, i),
                    "the reply is not the message that was sent");

        fprintf(stderr, "client %u: ok\n", i);
    }

    for (uint32_t i = 0; i < MULTIPLE_CLIENTS_TEST_NUM_CLIENTS; ++i) {
        testClientDisconnect(&clients[i]);
    }

    return AQUA_TEST_PASS;
}
