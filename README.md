# logbroker

[![CI](https://github.com/darshan-gittygit/logbroker/actions/workflows/ci.yml/badge.svg)](https://github.com/darshan-gittygit/logbroker/actions/workflows/ci.yml)

A log-structured message broker written from scratch in C++20 on Linux, in the style of Kafka: producers append messages to a durable, append-only log, and consumers read from it at their own pace by offset.

I'm building it as a learning project, to understand systems engineering in depth: file I/O and crash recovery, durability (`fsync`), networking (`epoll`), zero-copy transfer, and concurrency. Every design decision is recorded with its alternatives and trade-offs in [`docs/decisions.md`](docs/decisions.md).

> **Status:** M0 (project skeleton) in progress. No broker functionality yet.

## Roadmap

| Milestone | What it adds | Status |
|---|---|---|
| M0 | Build system, tests, sanitizers, hardware baseline | 🚧 in progress |
| M1 | Append-only log on disk: record format, CRC32C checksums, crash recovery | ⏳ |
| M2 | Log segments, sparse offset index, retention | ⏳ |
| M3 | Durability: `fsync` policies, group commit | ⏳ |
| M4 | TCP server: binary protocol, `epoll` event loop | ⏳ |
| M5 | Topics, partitions, consumer offsets | ⏳ |
| M6 | Batching, zero-copy fetch (`sendfile`), backpressure | ⏳ |
| M7 | Multi-core concurrency model | ⏳ |
| M8 | Replication (stretch goal) | ⏳ |

## Requirements

- Linux. Developed on Ubuntu 24.04 under WSL2.
- A C++20 compiler: GCC 13+ or Clang 18+
- CMake 3.25+ and Ninja

```bash
sudo apt install build-essential cmake ninja-build
```

GoogleTest is downloaded automatically by CMake (pinned to a release tag), so there's nothing else to install.

## Build and test

```bash
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
./build/logbroker
```

## Sanitizer builds

Sanitizers add runtime checks that catch bugs a normal build can miss. Each one uses its own build folder, so the normal build is never affected.

**AddressSanitizer + UndefinedBehaviorSanitizer** catch out-of-bounds access, use-after-free, leaks and undefined behaviour:

```bash
cmake -S . -B build-asan -G Ninja -DCMAKE_BUILD_TYPE=Debug -DBROKER_SANITIZE=address,undefined
cmake --build build-asan && ctest --test-dir build-asan --output-on-failure
```

**ThreadSanitizer** catches data races between threads. It can't be combined with ASan:

```bash
cmake -S . -B build-tsan -G Ninja -DCMAKE_BUILD_TYPE=Debug -DBROKER_SANITIZE=thread
cmake --build build-tsan && ctest --test-dir build-tsan --output-on-failure
```

### ThreadSanitizer on WSL2 / newer kernels

If the TSan build fails with `FATAL: ThreadSanitizer: unexpected memory mapping`, the kernel's address-space randomisation (ASLR) is placing the program where TSan expects its shadow memory to be. Reduce the randomisation and rebuild:

```bash
sudo sysctl vm.mmap_rnd_bits=28
```

This lasts only until WSL (or the machine) restarts, so run it again before each TSan session. It slightly weakens ASLR, which is acceptable on a development machine but not on a server.

## Project layout

```
logbroker/
├── CMakeLists.txt          build definition
├── include/logbroker/      public headers
├── src/                    library sources + the thin main program
├── tests/                  GoogleTest unit tests
└── docs/
    └── decisions.md        design decisions (ADRs) and roadmap
```

All real code lives in the `broker_core` library. The `logbroker` program and the `logbroker_tests` test runner both link against it.

## Benchmarks

None yet. Every number published here will come from a measured run, alongside its environment (CPU, kernel, filesystem, WSL2 or native, compiler and commit).
