# Disk baseline: fio on WSL2

Environment: see [environment.md](environment.md). Raw output: [raw/](raw/).
All writes: 1 MiB blocks, `psync`, 2 GiB, `--end_fsync=1` (time includes flushing to disk).

## Q1: sequential write

| Case | Runs (MiB/s) | Median |
|---|---|---|
| First-ever file (virtual disk grew) | 372 | n/a, one-time |
| Fresh file (deleted before each run) | 788, 642, 638 | **642** |
| Overwrite existing file | 953, 939 | ~946 |

**Ceiling used for broker comparisons: 642 MiB/s (fresh-file median).**
A log appends into new space, so the fresh-file case matches the broker's workload.

Notes:
- The first-ever run was ~40% slower than later fresh-file runs. Likely cause: the
  ext4.vhdx virtual disk growing on NTFS. To verify on native Linux.
- Overwrite is ~30% faster than fresh-file, i.e. the cost of allocating new blocks.
- Fresh-file runs varied by ~20%. Report the median and range, not the best run.


## Q2: 4 KiB write + fsync after every write

`--bs=4k --fsync=1 --size=64M --runtime=30`, fresh file each run.

| Run | IOPS (safe writes/s) | Throughput | fsync p50 | fsync p99 | fsync p99.9 |
|---|---|---|---|---|---|
| 1 | 184 | 737 KiB/s | ~5 ms | 16 ms | 101 ms |
| 2 | 223 | 895 KiB/s | ~5 ms | 10 ms | 33 ms |
| 3 | 230 | 923 KiB/s | 3.9 ms | 9.6 ms | 20 ms |

**Median: 223 safe writes/s.** Ceiling for an fsync-per-message policy on this machine (WSL2).

Notes:
- ~700x lower throughput than Q1 (0.87 vs 642 MiB/s): the cost is the number of fsyncs, not bytes.
- The write itself takes ~50–60 µs (median); fsync ~4–5 ms, so ~99% of each safe write is fsync.
- Long tail: fsync p99.9 up to 101 ms, max 223 ms.
- ~3 device writes per fsync (Disk stats), likely data + metadata/journal because the file
  grows on every write. Hypothesis for M3: preallocating segments (fallocate) may reduce this.
