# SPDX-License-Identifier: LGPL-2.1-or-later

# Add more tests with:
# aqua_add_test(name
#         SOURCES file.c
#         TIMEOUT 30
#         SERVICE_ARGS --arg
#         CLIENT_ARGS --arg
#         WILL_FAIL
# )

# basic test - sends one message and verifies the response
aqua_add_test(basic_test SOURCES basic_test.c TIMEOUT 10)

# sends messages of different sizes
aqua_add_test(payload_sizes SOURCES payload_sizes.c TIMEOUT 10)

# same as basic test, but for different queue types
# HGB and GB are too big for CI
foreach (type IN ITEMS EMB QMB MB DMB)
        aqua_add_test(queue_type_${type} SOURCES queue_types.c TIMEOUT 10
                SERVICE_ARGS --qtype ${type}
                CLIENT_ARGS ${type}
        )
endforeach()

# sends messages with different seeds, verifies they come back in the same order
aqua_add_test(message_order SOURCES message_order.c TIMEOUT 10)

# multiple connects and disconnects
aqua_add_test(reconnect SOURCES reconnect.c TIMEOUT 10)
