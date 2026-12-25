// SPDX-License-Identifier: LGPL-2.1-or-later

/**
 * Functional Test
 * Multiple connects and disconnects
 */

#include "dsp.h"
#include "test-utils.h"

#include <stdint.h>

#define RECONNECT_TEST_NUM_CONNECTS 8

int main(void) {
    struct TestClient client;

    for (uint32_t i = 0; i < RECONNECT_TEST_NUM_CONNECTS; ++i) {
        testClientConnect(&client, testServiceName(), SMBQ, i);
        testClientDisconnect(&client);
    }

    return AQUA_TEST_PASS;
}
