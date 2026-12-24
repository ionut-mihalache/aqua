// SPDX-License-Identifier: LGPL-2.1-or-later

/**
 * Basic echo service for testing.
 * Installs itself and prints READY on stdout for the test runner to know it is
 * ready.
 *
 * Usage: aqua_echo_service --name <service-id> [--qtype SMB|EMB|...|GB]
 */

#include "dsp-service.h"
#include "dsp.h"
#include "test-utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <threads.h>

#define ECHO_SERVICE_VERSION "1.0.0"

static int32_t s_ConnectHandle;
static int32_t s_CallHandle;

static int32_t s_ReturnHandles[OPENED_CONNECTIONS];
static mtx_t s_ReturnHandlesLock;
static cnd_t s_ReturnHandleSet;

static int sf_HandleConnects([[maybe_unused]] void *p_Arg) {
    while (true) {
        int32_t returnHandle = receiveConnectRequest(s_ConnectHandle);
        uint32_t connId = getConnectionId((uint32_t)returnHandle);

        if (connId >= OPENED_CONNECTIONS) {
            fprintf(stderr, "echo-service: invalid connection id %u\n",
                    connId);
            exit(EXIT_FAILURE);
        }

        mtx_lock(&s_ReturnHandlesLock);
        s_ReturnHandles[connId] = returnHandle;
        cnd_broadcast(&s_ReturnHandleSet);
        mtx_unlock(&s_ReturnHandlesLock);
    }

    return 0;
}

static int sf_HandleDisconnects([[maybe_unused]] void *p_Arg) {
    /**
     * TODO: receiveDisconnectRequest does not say which connection was
     * closed, so s_ReturnHandles keeps the old handle until a new client gets
     * the same connection id.
     */
    while (true) {
        receiveDisconnectRequest(s_ConnectHandle);
    }

    return 0;
}

static int32_t sf_GetReturnHandle(uint32_t p_ConnId) {
    int32_t returnHandle;

    mtx_lock(&s_ReturnHandlesLock);

    while (s_ReturnHandles[p_ConnId] == -1) {
        cnd_wait(&s_ReturnHandleSet, &s_ReturnHandlesLock);
    }
    returnHandle = s_ReturnHandles[p_ConnId];

    mtx_unlock(&s_ReturnHandlesLock);

    return returnHandle;
}

static void sf_Usage(const char *p_ProgName) {
    fprintf(stderr, "usage: %s --name <service-id> [--qtype SMB|...|GB]\n",
            p_ProgName);
    exit(EXIT_FAILURE);
}

int main(int argc, char *argv[]) {
    const char *name = NULL;
    enum QType qType = SMBQ;
    thrd_t connectThread, disconnectThread;
    uint8_t *callBuf;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--name") == 0) {
            if (i + 1 >= argc) {
                sf_Usage(argv[0]);
            }
            name = argv[++i];
        } else if (strcmp(argv[i], "--qtype") == 0) {
            if (i + 1 >= argc) {
                sf_Usage(argv[0]);
            }
            if (!testQType(argv[++i], &qType)) {
                sf_Usage(argv[0]);
            }
        } else {
            sf_Usage(argv[0]);
        }
    }

    if (name == NULL) {
        sf_Usage(argv[0]);
    }

    for (uint32_t i = 0; i < OPENED_CONNECTIONS; ++i) {
        s_ReturnHandles[i] = -1;
    }

    if (mtx_init(&s_ReturnHandlesLock, mtx_plain) != thrd_success ||
        cnd_init(&s_ReturnHandleSet) != thrd_success) {
        fprintf(stderr, "echo-service: could not create the lock\n");
        return EXIT_FAILURE;
    }

    callBuf = malloc(2 * sizeof(uint32_t) + (size_t)testGetMaxPayload(qType));
    if (callBuf == NULL) {
        fprintf(stderr, "echo-service: could not allocate the call buffer\n");
        return EXIT_FAILURE;
    }

    s_ConnectHandle = aquaCreateServerConnectInfo();
    s_CallHandle = aquaCreateServerCallInfo();
    aquaInstall(s_ConnectHandle, s_CallHandle, name, ECHO_SERVICE_VERSION,
                qType);

    if (thrd_create(&connectThread, sf_HandleConnects, NULL) != thrd_success ||
        thrd_create(&disconnectThread, sf_HandleDisconnects, NULL) !=
            thrd_success) {
        fprintf(stderr, "echo-service: could not start the threads\n");
        return EXIT_FAILURE;
    }

    /**
     * The runner waits for this line before it starts the client.
     */
    printf("READY\n");
    fflush(stdout);

    while (true) {
        uint32_t size, connId;

        aquaServerRecv(callBuf, s_CallHandle);

        memcpy(&size, callBuf, sizeof(size));
        memcpy(&connId, callBuf + sizeof(size), sizeof(connId));

        if (connId >= OPENED_CONNECTIONS) {
            fprintf(stderr, "echo-service: call from invalid connection %u\n",
                    connId);
            return EXIT_FAILURE;
        }

        aquaServerSend(sf_GetReturnHandle(connId),
                       callBuf + 2 * sizeof(uint32_t), size);
    }
}
