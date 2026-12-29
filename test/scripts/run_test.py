#!/usr/bin/env python3
# SPDX-License-Identifier: LGPL-2.1-or-later

"""Run one AQUA test: start the service, run the client, clean up.

Usage:
    run_test.py --service <path> [--service-arg=<arg>]... [--timeout <s>]
                [--ready-timeout <s>] -- <client> [<client-arg>...]

The service gets its id through "--name" and must print "READY" once it is
installed. The client gets the same id in AQUA_TEST_SERVICE.

Exit code: 0 if the test passed, 77 if the client skipped it, 1 otherwise.
"""

import argparse
import glob
import os
import signal
import subprocess
import sys
import threading
import time


def cleanup_shared_memory():
    # install-zone* is created by AQUA, aqua-test* by the tests
    files = glob.glob("/dev/shm/install-zone*") + glob.glob("/dev/shm/aqua-test*")
    for path in files:
        os.unlink(path)


def stop(process):
    process.terminate()
    try:
        process.wait(timeout=5)
    except subprocess.TimeoutExpired:
        process.kill()
        process.wait()


def read_service_output(service, ready):
    for line in service.stdout:
        print("[service]", line.rstrip(), flush=True)
        if line.strip() == "READY":
            ready.set()


def run_test(args):
    service_name = f"aqua-test-{os.getpid()}"
    client = None

    cleanup_shared_memory()

    service = subprocess.Popen(
        [args.service, "--name", service_name] + args.service_arg,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
    )

    ready = threading.Event()
    reader = threading.Thread(target=read_service_output, args=(service, ready), daemon=True)
    reader.start()

    try:
        deadline = time.monotonic() + args.ready_timeout
        while not ready.wait(0.05):
            if service.poll() is not None:
                print(f"[runner] service exited early (code {service.returncode})")
                return 1
            if time.monotonic() > deadline:
                print(f"[runner] service not ready after {args.ready_timeout} s")
                return 1

        client = subprocess.Popen(args.client, env={**os.environ, "AQUA_TEST_SERVICE": service_name})
        try:
            result = client.wait(timeout=args.timeout)
        except subprocess.TimeoutExpired:
            print(f"[runner] client did not finish in {args.timeout} s")
            return 1

        print(f"[runner] client exited with code {result}")

        # If the service ended in any other way than by our signals, it
        # crashed during the test. Checked after stop(), because a crashing
        # process still looks alive while its core dump is written
        stop(service)
        if service.returncode not in (-signal.SIGTERM, -signal.SIGKILL):
            print(f"[runner] service died during the test (code {service.returncode})")
            return 1

        return result if result in (0, 77) else 1
    finally:
        if client is not None:
            stop(client)
        stop(service)
        reader.join(timeout=5)
        cleanup_shared_memory()


def main():
    parser = argparse.ArgumentParser(description="Run one AQUA test.")
    parser.add_argument("--service", required=True, help="service executable")
    parser.add_argument("--service-arg", action="append", default=[],
                        help="argument for the service (repeat for several)")
    parser.add_argument("--timeout", type=float, default=30,
                        help="seconds the client may run")
    parser.add_argument("--ready-timeout", type=float, default=10,
                        help="seconds the service may take to print READY")
    parser.add_argument("client", nargs="+", help="client command, after --")
    args = parser.parse_args()

    # Exit normally on SIGTERM, so that the cleanup in run_test() still runs
    signal.signal(signal.SIGTERM, lambda signum, frame: sys.exit(1))

    sys.exit(run_test(args))


if __name__ == "__main__":
    main()
