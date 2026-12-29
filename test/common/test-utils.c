// SPDX-License-Identifier: LGPL-2.1-or-later

#include "test-utils.h"
#include "dsp-client.h"
#include "dsp.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <process.h>
#else
#include <unistd.h>
#endif

/**
 * packs each queue type into a struct with its name and max payload
 */
static const struct {
    const char *m_Name;
    enum QType m_Type;
    uint32_t m_MaxPayload;
} s_QTypes[] = {
    {"SMB", SMBQ, SMB}, {"EMB", EMBQ, EMB}, {"QMB", QMBQ, QMB},
    {"HMB", HMBQ, HMB}, {"MB", MBQ, MB},    {"DMB", DMBQ, DMB},
    {"HGB", HGBQ, HGB}, {"GB", GBQ, GB},
};

#define QTYPES_NUMBER (sizeof(s_QTypes) / sizeof(s_QTypes[0]))

static int sf_GetPid(void) {
#ifdef _WIN32
    return _getpid();
#else
    return (int)getpid();
#endif
}

const char *testServiceName(void) {
    const char *name = getenv(AQUA_TEST_SERVICE_ENV);

    TEST_ASSERT(name != NULL && name[0] != '\0',
                "%s is not set; run the test through ctest or run_test.py",
                AQUA_TEST_SERVICE_ENV);

    return name;
}

bool testQType(const char *p_Str, enum QType *p_Type) {
    for (size_t i = 0; i < QTYPES_NUMBER; ++i) {
        if (strcmp(p_Str, s_QTypes[i].m_Name) == 0) {
            *p_Type = s_QTypes[i].m_Type;
            return true;
        }
    }

    return false;
}

uint32_t testGetMaxPayload(enum QType p_Type) {
    for (size_t i = 0; i < QTYPES_NUMBER; ++i) {
        if (s_QTypes[i].m_Type == p_Type) {
            return s_QTypes[i].m_MaxPayload;
        }
    }

    TEST_ASSERT(false, "unknown queue type %d", (int)p_Type);
    return 0;
}

void testClientConnect(struct TestClient *p_Client, const char *p_Service,
                       enum QType p_Type, uint32_t p_Idx) {
    char returnQName[RETURNQ_NAME_MAX_SIZE];
    char responseQName[RETURNQ_NAME_MAX_SIZE];
    int32_t connRequestHandle;

    /**
     * aquaClientRecv returns the payload size (uint32_t) +
     * the payload, so the receive buffer must be large enough to hold both.
     */
    p_Client->m_RecvBuf =
        malloc(sizeof(uint32_t) + (size_t)testGetMaxPayload(p_Type));
    TEST_ASSERT(p_Client->m_RecvBuf != NULL,
                "could not allocate the receive buffer");
    p_Client->m_QType = p_Type;

    p_Client->m_ConnectHandle = aquaCreateClientConnectInfo();
    p_Client->m_CallHandle = aquaCreateClientCallInfo();
    aquaInitClientConnection(p_Client->m_ConnectHandle, p_Client->m_CallHandle,
                             p_Service);

    p_Client->m_ReturnHandle = aquaCreateClientReturnInfo();
    connRequestHandle = aquaCreateClientConnRequestInfo();

    /**
     * Queue names are unique among the clients that are connected at the same
     * time: the pid tells processes apart, p_Idx the clients of one process.
     */
    snprintf(returnQName, sizeof(returnQName), "%s-%d-%u-return",
             AQUA_TEST_NAME_PREFIX, sf_GetPid(), p_Idx);
    snprintf(responseQName, sizeof(responseQName), "%s-%d-%u-response",
             AQUA_TEST_NAME_PREFIX, sf_GetPid(), p_Idx);

    // change sizes in the future if needed, default sizes are good for now
    aquaSetClientConnRequestInfo(connRequestHandle, returnQName,
                                 RETURNQ_MAX_SIZE, responseQName,
                                 RETURN_RESPONSEQ_MAX_SIZE, p_Type);

    aquaConnect(p_Client->m_ReturnHandle, p_Client->m_ConnectHandle,
                connRequestHandle);
}

void testClientDisconnect(struct TestClient *p_Client) {
    aquaDisconnect(p_Client->m_ConnectHandle, p_Client->m_ReturnHandle);

    free(p_Client->m_RecvBuf);
    p_Client->m_RecvBuf = NULL;
}

void testClientSend(struct TestClient *p_Client, const void *p_Data,
                    uint32_t p_Size) {
    TEST_ASSERT(p_Size <= testGetMaxPayload(p_Client->m_QType),
                "a payload of %u bytes does not fit in one message", p_Size);

    aquaClientSend(p_Client->m_CallHandle, (void *)p_Data, p_Size);
}

uint32_t testClientRecv(struct TestClient *p_Client, void *p_Out,
                        uint32_t p_OutSize) {
    uint32_t size;

    aquaClientRecv(p_Client->m_RecvBuf, p_Client->m_ReturnHandle);

    memcpy(&size, p_Client->m_RecvBuf, sizeof(size));
    TEST_ASSERT(size <= p_OutSize,
                "received %u bytes, but the buffer only holds %u", size,
                p_OutSize);

    memcpy(p_Out, p_Client->m_RecvBuf + sizeof(size), size);

    return size;
}

struct Xorshift32State {
    uint32_t m_Value;
};

// Seed mixer before using xorshift32
static uint32_t sf_MixSeed32(uint32_t p_Seed) {
    p_Seed += 0x9e3779b9u;
    p_Seed ^= p_Seed >> 16;
    p_Seed *= 0x85ebca6bu;
    p_Seed ^= p_Seed >> 13;
    p_Seed *= 0xc2b2ae35u;
    p_Seed ^= p_Seed >> 16;

    // xorshift32 never leaves the state 0, so the seed must not map to it.
    if (p_Seed == 0) {
        p_Seed = 0x6d2b79f5u;
    }
    return p_Seed;
}

static uint32_t sf_Xorshift32(struct Xorshift32State *p_State) {
    uint32_t x = p_State->m_Value;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return p_State->m_Value = x;
}

void testFillPayload(uint8_t *p_Buf, uint32_t p_Size, uint32_t p_Seed) {
    struct Xorshift32State state = {.m_Value = sf_MixSeed32(p_Seed)};

    for (uint32_t i = 0; i < p_Size; ++i) {
        p_Buf[i] = (uint8_t)sf_Xorshift32(&state);
    }
}

bool testCheckPayload(const uint8_t *p_Buf, uint32_t p_Size, uint32_t p_Seed) {
    struct Xorshift32State state = {.m_Value = sf_MixSeed32(p_Seed)};

    for (uint32_t i = 0; i < p_Size; ++i) {
        if (p_Buf[i] != (uint8_t)sf_Xorshift32(&state)) {
            fprintf(stderr, "payload differs at byte %u of %u\n", i, p_Size);
            return false;
        }
    }

    return true;
}
