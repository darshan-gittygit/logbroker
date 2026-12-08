# Decisions and roadmap

Each decision (ADR) records: **ID · Title · Status (proposed / accepted / superseded) · Context · Decision · Alternatives considered · Consequences · Date.**

## Working agreement (accepted, 2026-12-01)
- Darshan writes the code. Claude mentors: theory first, explains WHY plus the alternatives and trade-offs, reviews code, points out bugs.
- Each milestone: concept → design decisions → implementation plan → testing → benchmarks.
- No invented benchmark numbers. Everything is measured on our own hardware, with the environment recorded.
- Interview-style questions on every decision.

## Roadmap
| # | Milestone | Status |
|---|---|---|
| M0 | Skeleton: CMake, sanitizers, test and benchmark harness, baseline disk measurements | in progress (environment setup + CMake skeleton assigned 2026-12-02) |
| M1 | Single-partition append-only log: record format, CRC, torn-tail recovery | not started |
| M2 | Segments, sparse index, read-by-offset, retention | not started |
| M3 | Durability: fsync policies, group commit | not started (set up native dual-boot before this) |
| M4 | Network server: binary protocol, epoll loop, produce/fetch | not started |
| M5 | Topics, partitions, committed consumer offsets | not started |
| M6 | Batching, sendfile zero-copy, backpressure | not started |
| M7 | Concurrency model (thread-per-core vs pool, io_uring?) | not started |
| M8 | Replication (stretch) | not started |

## Decisions

### ADR-001 · Storage model: append-only segmented log · accepted · 2026-12-01
- **Context:** We need a broker design that teaches systems fundamentals and has good throughput.
- **Decision:** Log-structured, Kafka-style. Immutable records are appended to segment files, and consumers track their own offsets.
- **Alternatives:** Queue with delete (RabbitMQ classic queues): rejected because every ack is a random write and there's no replay. In-memory pub/sub (Redis): rejected because there's no durability.
- **Consequences:** Sequential I/O, cheap consumers, replay at no extra cost. We have to build retention, recovery and the index ourselves.

### ADR-002 · Language standard: C++20 · accepted · 2026-12-02
- **Decision:** C++20, using GCC and Clang from Ubuntu 24.04.
- **Alternatives:** C++17: wider compiler support, but no std::span, std::endian, concepts or std::jthread.
- **Consequences:** We can use std::span for buffer views and std::endian for the byte-order decision. std::expected is C++23, so the storage layer needs its own Result type or exceptions (decided in M1).

### ADR-003 · Environment: WSL2 for development, native Linux before M3 · accepted · 2026-12-02
- **Context:** Darshan only has WSL2. WSL2 is a real Linux kernel in a Hyper-V VM. Disk I/O goes ext4 → ext4.vhdx → Hyper-V → NTFS → SSD, and /mnt/c goes through a 9P file server.
- **Decision:** Develop on WSL2 (Ubuntu 24.04) with the repo in the WSL ext4 filesystem (~/code), never /mnt/c. Set up dual-boot Ubuntu 24.04 before the M3 durability benchmarks.
- **Alternatives:** Dual-boot now: setup cost and risk up front. Live USB: would benchmark the USB stick. Cloud VM: costs money and is still virtualized, but could be useful for the M4/M7 network tests.
- **Consequences:** Every benchmark result carries an environment label (WSL2 or native), and the two are never compared without saying so. perf is awkward on the WSL kernel; revisit at M1.

### ADR-004 · Test and benchmark frameworks: GoogleTest + Google Benchmark · accepted · 2026-12-02
- **Decision:** GoogleTest (including death tests for the fail-fast-on-fsync-error rule) and Google Benchmark, pulled in through CMake FetchContent pinned to release tags.
- **Alternatives:** Catch2 or doctest (lighter, nicer syntax), nanobench, hand-rolled timing (easily broken by the optimizer).
- **Consequences:** Industry-standard tools, nothing installed system-wide, versions pinned for reproducible builds.

### ADR-007 · Project layout: core library + thin executables · accepted · 2026-12-05
- **Decision:** All real code lives in the `broker_core` static library (headers in `include/logbroker/`). The `logbroker` program and `logbroker_tests` both link it.
- **Why:** Tests can't call code compiled into another executable. A thin `main` keeps the program and the tests on the same code.
- **Alternatives:** Everything in `main.cpp` (untestable); compiling sources twice into both executables (slower, and the two copies can drift apart).

### ADR-008 · Strict C++20 everywhere; per-target warnings; global sanitizers · accepted · 2026-12-05
- **Decision:** `CMAKE_CXX_EXTENSIONS OFF` set before any target. `broker_core` requires `cxx_std_20` as `PUBLIC`. `-Wall -Wextra -Wpedantic` are `PRIVATE` on each of our targets. Sanitizers are global, controlled by `BROKER_SANITIZE`.
- **Evidence:** A `-v` build showed `gnu++20`/`gnu++20`/`c++17` before the fix and `c++20` on all files after.
- **Why global sanitizers:** They must instrument all code, including GoogleTest (TSan reports false positives otherwise). Warnings are our own style choice for our own code, so they stay per-target.

### Pending
- ADR-005 · On-disk record format: Darshan to propose. Candidate from the guide: len u32 | crc32c u32 | magic u8 | attrs u8 | offset u64 | ts i64 | key_len u32 | key | val_len u32 | value
- ADR-006 · Error-handling style in the storage layer (exceptions / error codes / Result type): decided in M1
- Repo name: Darshan to create on GitHub (darshan-gittygit) and clone into ~/code in WSL
