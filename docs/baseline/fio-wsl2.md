# Disk baseline: fio on WSL2

Environment: see [environment.md](environment.md). Raw output: [raw/](raw/).
All writes: 1 MiB blocks, `psync`, 2 GiB, `--end_fsync=1` (time includes flushing to disk).

## Summary (WSL2, medians of 3 runs)

| Workload | Result | Relevance |
|---|---|---|
| Q1 Sequential write, 1 MiB, fresh file | **642 MiB/s** | Ceiling for log appends (M1) |
| Q2 4 KiB write + fsync each | **223 writes/s**, fsync p50 ~5 ms | Ceiling for fsync-per-message (M3) |
| Q3a Sequential read from disk | **740 MiB/s** | Lagging consumers (M2) |
| Q3b Sequential read from page cache | **~9.5 GiB/s**, CPU-bound | Tailing consumers; zero-copy target (M6) |
| Q4 Random 4 KiB read, depth 1 | **3952 IOPS** (15.4 MiB/s) | Worst case for scattered reads (M2, M7) |

All WSL2 results; to be repeated on native Linux before M3 (ADR-003).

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

## Q3: sequential read, 1 MiB blocks

| Case | Runs (MiB/s) | Median | CPU (sys) | Device reads |
|---|---|---|---|---|
| a. From disk (`--direct=1`) | 647, 740, 760 | **740** | ~6% | ~2 GiB per run |
| b. From page cache (`--invalidate=0`, after warm-up) | 9526, 9309, 9990 | **9526** | ~97–99% | 0 |

- Page-cache reads are ~13x faster than device reads: a tailing consumer vs a lagging one.
- Cached reads are CPU-bound: one core copying page cache → user buffer. This copy is
  what `sendfile` (M6) removes.
- Cached runs lasted only ~0.2 s each, so they're less precise; treat ~13x as approximate.

**Methodology lesson:** the first Q3b attempt read from disk despite a warm-up, because fio
defaults to `invalidate=1` (drops the file's page cache before each job). Caught by checking
`Disk stats` (~2 GiB read), not the headline number. Fixed with `--invalidate=0`;
verified with `sdd: ios=0`. Always confirm a benchmark exercised the intended path.

## Q4: random 4 KiB reads from disk

`--rw=randread --bs=4k --direct=1 --runtime=30 --time_based`, 2 GiB file, 1 request in flight.

| Run | IOPS | MiB/s | read p50 | read p99 |
|---|---|---|---|---|
| 1 | 3952 | 15.4 | ~221 µs | 619 µs |
| 2 | 3947 | 15.4 | 219 µs | 652 µs |
| 3 | 3983 | 15.6 | 223 µs | 627 µs |

**Median: 3952 IOPS (15.4 MiB/s).** ~48x lower throughput than sequential reads.

- Explained by latency at queue depth 1: 1 / ~250 µs ≈ 4000 IOPS (Little's law).
- More throughput needs more requests in flight (threads / io_uring, M7).
- Very stable (<1% spread); reads involve no allocation or flushing.
