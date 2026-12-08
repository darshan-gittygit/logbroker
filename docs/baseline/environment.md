## Summary (WSL2, medians of 3 runs)

| Workload | Result | Relevance |
|---|---|---|
| Q1 Sequential write, 1 MiB, fresh file | **642 MiB/s** | Ceiling for log appends (M1) |
| Q2 4 KiB write + fsync each | **223 writes/s**, fsync p50 ~5 ms | Ceiling for fsync-per-message (M3) |
| Q3a Sequential read from disk | **740 MiB/s** | Lagging consumers (M2) |
| Q3b Sequential read from page cache | **~9.5 GiB/s**, CPU-bound | Tailing consumers; zero-copy target (M6) |
| Q4 Random 4 KiB read, depth 1 | **3952 IOPS** (15.4 MiB/s) | Worst case for scattered reads (M2, M7) |

All WSL2 results; to be repeated on native Linux before M3 (ADR-003).

# Benchmark environment

Recorded: 2026-12-07 09:56 UTC

```
CPU:        12th Gen Intel(R) Core(TM) i5-1240P
Threads:    16
RAM:        7.6Gi (visible to WSL)
Kernel:     6.6.87.2-microsoft-standard-WSL2
OS:         Ubuntu 24.04.5 LTS
Platform:   WSL2 (Hyper-V VM; disk = ext4 inside ext4.vhdx on NTFS)
Filesystem: ext4
GCC:        g++ (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0
Clang:      Ubuntu clang version 18.1.3 (1ubuntu1)
CMake:      cmake version 3.28.3
fio:        fio-3.36
```
