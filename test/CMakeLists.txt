# SPDX-License-Identifier: LGPL-2.1-or-later

if (NOT LINUX)
        message(STATUS "Only Linux tests supported for now; Skipping tests")
        return()
endif()

find_package(Python3 REQUIRED COMPONENTS Interpreter)
find_package(Threads REQUIRED)

set(AQUA_TEST_RUNNER ${CMAKE_CURRENT_SOURCE_DIR}/scripts/run_test.py)

add_library(aqua_test_common STATIC
        ${PROJECT_SOURCE_DIR}/test/common/test-utils.c
)

target_include_directories(aqua_test_common PUBLIC
        ${PROJECT_SOURCE_DIR}/test/common
        ${PROJECT_SOURCE_DIR}/include
        ${PROJECT_SOURCE_DIR}/core/client/include
        ${PROJECT_SOURCE_DIR}/core/service/include
        ${PROJECT_SOURCE_DIR}/platform/linux/include
)

target_compile_definitions(aqua_test_common PUBLIC
        _GNU_SOURCE
)

target_compile_options(aqua_test_common PUBLIC -Wall -Wextra -Werror)

target_link_libraries(aqua_test_common PUBLIC aqua Threads::Threads)

# for the moment every test uses the basic echo service
add_executable(aqua_echo_service common/echo-service.c)

target_link_libraries(aqua_echo_service PRIVATE aqua_test_common)

# aqua_add_test(<name> SOURCES <file>...
#               [TIMEOUT <seconds>]
#               [WILL_FAIL]
#               [SERVICE_ARGS <arg>...]
#               [CLIENT_ARGS <arg>...])
#
# Builds <name> from SOURCES and registers it with CTest. The runner starts
# aqua_echo_service (with SERVICE_ARGS), waits until it is ready, runs <name>
# (with CLIENT_ARGS) and cleans up. TIMEOUT is how long the client may run
# (default 30 s). WILL_FAIL marks a test for a known, open bug: link the issue
# in a comment next to it.
function(aqua_add_test p_Name)
        cmake_parse_arguments(T
                "WILL_FAIL"
                "TIMEOUT"
                "SOURCES;SERVICE_ARGS;CLIENT_ARGS"
                ${ARGN}
        )

        if (NOT T_SOURCES)
                message(FATAL_ERROR "aqua_add_test(${p_Name}): missing SOURCES")
        endif()

        if (NOT T_TIMEOUT)
                set(T_TIMEOUT 30)
        endif()

        add_executable(${p_Name} ${T_SOURCES})
        target_link_libraries(${p_Name} PRIVATE aqua_test_common)

        set(runner_args)
        foreach (arg IN LISTS T_SERVICE_ARGS)
                list(APPEND runner_args "--service-arg=${arg}")
        endforeach()

        add_test(NAME ${p_Name}
                COMMAND ${Python3_EXECUTABLE} ${AQUA_TEST_RUNNER}
                        --service $<TARGET_FILE:aqua_echo_service>
                        --timeout ${T_TIMEOUT}
                        ${runner_args}
                        --
                        $<TARGET_FILE:${p_Name}>
                        ${T_CLIENT_ARGS}
        )

        # Safety net in case something bad happens in the runner
        # Normally the runner timeouts itself
        math(EXPR ctest_timeout "${T_TIMEOUT} + 30")

        set_tests_properties(${p_Name} PROPERTIES
                LABELS functional
                RESOURCE_LOCK aqua_shm
                SKIP_RETURN_CODE 77
                TIMEOUT ${ctest_timeout}
        )

        if (T_WILL_FAIL)
                set_tests_properties(${p_Name} PROPERTIES WILL_FAIL TRUE)
        endif()
endfunction()

add_subdirectory(functional)
