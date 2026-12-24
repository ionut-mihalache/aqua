# SPDX-License-Identifier: LGPL-2.1-or-later

# Add more tests with:
# aqua_add_test(name
#         SOURCES file.c
#         TIMEOUT 30
#         SERVICE_ARGS --arg
#         CLIENT_ARGS --arg
#         WILL_FAIL
# )

aqua_add_test(basic_test SOURCES basic_test.c TIMEOUT 10)
