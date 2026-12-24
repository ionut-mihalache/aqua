// SPDX-License-Identifier: LGPL-2.1-or-later

#ifndef __AQUA_TEST_UTILS_H_
#define __AQUA_TEST_UTILS_H_

#include "dsp.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/**
 * Exit codes used.
 * 77 is standard skip code for ctest
 */
#define AQUA_TEST_PASS 0
#define AQUA_TEST_FAIL 1
#define AQUA_TEST_SKIP 77

/**
 * Environment variable : tells the client which service name to connect to
 * Set by the test runner
 */
#define AQUA_TEST_SERVICE_ENV "AQUA_TEST_SERVICE"

/**
 * For easier cleanup, all shm objects created start with this prefix.
 * This makes it easier to remove them at the end
 */
#define AQUA_TEST_NAME_PREFIX "aqua-test"

/**
 * Helper macro that mimics assert()
 * tests p_Cond and if it is false, prints the file and line number, the
 * condition that failed, and a printf-style message, then exits with
 * AQUA_TEST_FAIL.
 */
#define TEST_ASSERT(p_Cond, ...)                                               \
    do {                                                                       \
        if (!(p_Cond)) {                                                       \
            fprintf(stderr, "%s:%d: assertion failed: %s\n    ", __FILE__,     \
                    __LINE__, #p_Cond);                                        \
            fprintf(stderr, __VA_ARGS__);                                      \
            fputc('\n', stderr);                                               \
            exit(AQUA_TEST_FAIL);                                              \
        }                                                                      \
    } while (0)

struct TestClient {
    int32_t m_ConnectHandle;
    int32_t m_CallHandle;
    int32_t m_ReturnHandle;
    enum QType m_QType;
    uint8_t *m_RecvBuf;
};

/**
 * The service id the echo service was installed with (set by the runner).
 */
const char *testServiceName(void);

// tests if p_Str is a valid queue type name and sets p_Type to it if it is.
bool testQType(const char *p_Str, enum QType *p_Type);

// searches the queue type table and returns the max payload for p_Type
uint32_t testGetMaxPayload(enum QType p_Type);

/**
 * Connects to p_Service with queues of type p_Type. p_Idx tells apart several
 * clients of the same process
 */
void testClientConnect(struct TestClient *p_Client, const char *p_Service,
                       enum QType p_Type, uint32_t p_Idx);

void testClientDisconnect(struct TestClient *p_Client);

void testClientSend(struct TestClient *p_Client, const void *p_Data,
                    uint32_t p_Size);

/**
 * Waits for one reply and copies its payload into p_Out. Fails the test if
 * the payload does not fit in p_OutSize bytes. Returns the payload size.
 */
uint32_t testClientRecv(struct TestClient *p_Client, void *p_Out,
                        uint32_t p_OutSize);

/**
 * Both testFillPayload and testCheckPayload use xorshift32 to generate
 * pseudo-random bytes based on the provided seed. The testFillPayload function
 * populates the buffer with these bytes, while testCheckPayload verifies that
 * the received buffer matches the expected sequence generated.
 */

/**
 * Fill p_Buf with pseudo-random bytes, based on p_Seed.
 */
void testFillPayload(uint8_t *p_Buf, uint32_t p_Size, uint32_t p_Seed);

/**
 * Checks bytes written by testFillPayload with the same seed.
 */
bool testCheckPayload(const uint8_t *p_Buf, uint32_t p_Size, uint32_t p_Seed);

#endif // __AQUA_TEST_UTILS_H_
