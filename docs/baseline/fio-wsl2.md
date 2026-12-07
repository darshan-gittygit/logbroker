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
