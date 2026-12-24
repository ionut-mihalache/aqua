# Tests

Automated tests for AQUA, run with [CTest](https://cmake.org/cmake/help/latest/manual/ctest.1.html). They currently run on Linux only.

The folders `cpp/`, `java/` and `php/` hold the older examples and benchmarks. They are not part of the automated suite.

## Running the tests

From the repository root:

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Debug -DAQUA_BUILD_TESTS=ON
cmake --build build -j$(nproc)
ctest --test-dir build --output-on-failure
```

Useful options:

- `ctest --test-dir build -R basic_test` runs only the tests whose name matches `basic_test`.
- `ctest --test-dir build -L functional` runs only the functional tests.
- `ctest --test-dir build -V` shows the output of passing tests too.

Requirements: CMake, a C compiler and Python 3. CI runs the same commands for every pull request (the `linux-tests` job in `.github/workflows/build.yml`).

> **Note:** the runner removes `/dev/shm/install-zone*` and `/dev/shm/aqua-test*` before and after each test. Do not run the tests while another AQUA service is running on the same machine.

## How a test runs

Each functional test is one client program. `scripts/run_test.py`:

1. removes the shared memory left behind by earlier runs;
2. starts `aqua_echo_service` (`common/echo-service.c`), which installs a service and prints `READY`;
3. starts the client, passing the service id in the `AQUA_TEST_SERVICE` environment variable;
4. stops both processes (SIGTERM, then SIGKILL) and removes the shared memory again.

The test fails if:

- the client fails;
- the client runs longer than its timeout;
- the service does not become ready;
- the service dies during the test.

The echo service sends every message back, unchanged, to the client that sent it.

Tests do not run in parallel: they share names in `/dev/shm`, and only one service can be installed at a time (see [#20](https://github.com/ionut-mihalache/aqua/issues/20)).

## Layout

```
test/
├── CMakeLists.txt        # aqua_test_common, aqua_echo_service, aqua_add_test()
├── common/
│   ├── test-utils.h/.c   # client helpers, TEST_ASSERT, payload generation and checking
│   └── echo-service.c    # the service all functional tests talk to
├── scripts/
│   └── run_test.py       # starts the service, runs the client, cleans up
└── functional/
    ├── CMakeLists.txt    # one line per test
    └── basic_test.c
```

## Adding a test

1. Write the client in `functional/<name>.c`. Helpers can be found in `common/test-utils.h`:

   ```c
   struct TestClient client;

   testClientConnect(&client, testServiceName(), SMBQ, 0);
   testClientSend(&client, data, size);
   size = testClientRecv(&client, reply, sizeof(reply));
   TEST_ASSERT(size == expected, "expected %u bytes, got %u", expected, size);
   testClientDisconnect(&client);

   return AQUA_TEST_PASS;
   ```

2. Add the test in the CMake file in functional (`functional/CMakeLists.txt`). Example:

   ```cmake
   aqua_add_test(<name> SOURCES <name>.c TIMEOUT 10)
   ```

   Options:

   - `SERVICE_ARGS --qtype EMB` installs the echo service with another queue type.
   - `CLIENT_ARGS ...` passes arguments to the client.
   - `WILL_FAIL` marks a test for a known open bug. Link the issue in a comment.

Conventions:

| Exit code | Meaning |
|-----------|---------|
| `AQUA_TEST_PASS` (0) | passed |
| `AQUA_TEST_FAIL` (1) | failed; `TEST_ASSERT` exits with it |
| `AQUA_TEST_SKIP` (77) | skipped |

- Clients that run at the same time need different queue names. `testClientConnect` builds them from the pid and its `p_Idx` argument, so give each thread its own index.
- Name any other shared memory object a test creates with the `AQUA_TEST_NAME_PREFIX` prefix (`aqua-test`), so the runner can clean it up.

## Running a test by hand

```bash
python3 test/scripts/run_test.py --service build/test/aqua_echo_service -- build/test/functional/basic_test
```

`--service-arg=<arg>` passes an argument to the service (repeat it for several). `--timeout` and `--ready-timeout` change the limits.

## Limitations for now

The echo service is very basic, which limits the tests that can be written with it.
Plans for more advanced tests:
1. A generic service, starting from the echo service, that can be customised using flags.
2. A more advanced service that can handle multiple clients at the same time.
3. Tests that start the service and the clients themselves using `fork()`. This offers the most flexibility, but may be hard to implement on all platforms.
