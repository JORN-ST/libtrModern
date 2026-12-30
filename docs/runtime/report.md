# TR-181 on Linux: Process Memory and CPU Time After Switching to Offsets

## Results for device designers

In a process using C and C++ simultaneously, median RSS fell by 580 KiB on
both computers. Of that difference, 240 KiB corresponds to the change in
anonymous memory. The C-only variant saved 248 KiB RSS, and the C++ variant
saved 308 KiB. Each variant read the same 3,832 parameters.

In the mixed test reading one path character and access permissions in a
fixed random order, CPU time per parameter fell by 48.2% on Linux host A
and 46.2% on Linux host B. The benefit was much smaller when scanning all text.
The scan fell by 3.3% on Linux host A; on Linux host B it changed by +0.1%, with
results on both sides of zero.

**Regressions.** On Linux host B, reading the length in C++ cost 0.616 instead of
0.349 ns per record (+75.3% in paired comparisons). A C access scan cost
0.321 instead of 0.290 ns (+10.5%). The full C++ scan slowed by 1.9% on
Linux host A. In all three cases, the direction was consistent in all
21 pairs. Inspect generated code and vectorization before attributing the
cause to a particular instruction. C++ already knew the length through
`std::string_view`; the previous C implementation called `strlen`.

## Why RSS changed more than table size

[The static measurement](../model-memory.md) covered two ELF sections.
This report reads the whole test process's memory after traversing the
model. On both hosts, PIE executables contained 7,667 RELATIVE relocations
for one API and 15,331 for both. After the change, only 3 remained. The
difference for both APIs corresponds to `3832 × 2 pointers × 2 tables`.
Each ELF64 Rela entry in these files is 24 B. Removing 15,328 entries
means 359.25 KiB less relocation data. Removing pointers also reduces
loader writes to data pages. Section sizes, alignment, page mapping and
shared libraries all affect process measurements. Further analysis is
needed to attribute every RSS byte to one section.

RSS counts resident pages in full. PSS apportions shared-page costs among
processes. Private Dirty is privately modified pages. Anonymous is resident
anonymous memory. These columns partially describe the same pages and
should not be added together. An RSS difference does not mean that the same
number of bytes of RAM has been permanently freed on the device. Do not
multiply it by the number of managed ONTs.

## Interpreting the results

Memory tables show medians and the after-minus-before difference in KiB.
CPP means C++; BOTH means alternating C and C++ runs in one process. CPU
time is in ns per parameter for one API. In BOTH, the denominator includes
both runs. Values below 1 ns are average per-element loop costs, not the
latency of a single call. Before and after columns are separate medians.
CPU change is the median of 21 percentage changes computed separately for
each pair. Its sign can therefore differ from the ratio of the medians.
A negative value means less time. Q1 and Q3 are quartiles of paired
changes, not a confidence interval.

- **access** sums access permissions sequentially, 2,048 passes.
- **random** reads the path byte at index 7 and access permissions, for
  512 passes over the same Fisher–Yates permutation with seed 42. The index
  is known; the test does not search for a name in the table.
- **length** sums path lengths sequentially, 512 passes.
- **scan** reads permissions and every path byte, computes a checksum,
  checks the type and final NUL, for 16 passes. Checksum arithmetic is part
  of the measured cost.

## Linux host A

| API | RSS KiB | PSS KiB | Private Dirty KiB | Anonymous KiB |
|---|---:|---:|---:|---:|
| C | 2080 → 1832 (-248) | 594 → 346 (-248) | 200 → 112 (-88) | 200 → 112 (-88) |
| CPP | 2140 → 1832 (-308) | 654 → 346 (-308) | 260 → 112 (-148) | 260 → 112 (-148) |
| BOTH | 2412 → 1832 (-580) | 926 → 346 (-580) | 352 → 112 (-240) | 352 → 112 (-240) |

| API | Test | CPU ns before | CPU ns after | CPU change | Q1 … Q3 | Faster pairs | Wall time ns before → after |
|---|---|---:|---:|---:|---:|---:|---:|
| C | access | 2.374 | 0.618 | -74.0% | -74.1% … -73.9% | 21/21 | 2.374 → 0.618 |
| C | random | 3.837 | 3.016 | -21.4% | -22.2% … -20.9% | 21/21 | 3.837 → 3.017 |
| C | length | 8.859 | 0.807 | -90.9% | -90.9% … -90.9% | 21/21 | 8.860 → 0.807 |
| C | scan | 103.327 | 95.355 | -7.7% | -8.1% … -7.5% | 21/21 | 103.354 → 95.386 |
| CPP | access | 1.074 | 0.671 | -37.5% | -37.7% … -37.4% | 21/21 | 1.074 → 0.671 |
| CPP | random | 7.150 | 3.060 | -57.4% | -57.5% … -56.9% | 21/21 | 7.151 → 3.061 |
| CPP | length | 1.073 | 0.764 | -28.9% | -29.2% … -28.2% | 21/21 | 1.073 → 0.764 |
| CPP | scan | 95.333 | 97.164 | +1.9% | +1.8% … +2.5% | 0/21 | 95.356 → 97.185 |
| BOTH | access | 1.795 | 0.656 | -63.5% | -63.9% … -63.1% | 21/21 | 1.795 → 0.656 |
| BOTH | random | 5.849 | 3.036 | -48.2% | -48.4% … -47.8% | 21/21 | 5.850 → 3.044 |
| BOTH | length | 5.197 | 0.778 | -85.0% | -85.2% … -85.0% | 21/21 | 5.198 → 0.778 |
| BOTH | scan | 99.438 | 96.258 | -3.3% | -3.7% … -3.1% | 21/21 | 99.520 → 96.269 |

## Linux host B

| API | RSS KiB | PSS KiB | Private Dirty KiB | Anonymous KiB |
|---|---:|---:|---:|---:|
| C | 2284 → 2036 (-248) | 631 → 383 (-248) | 204 → 116 (-88) | 204 → 116 (-88) |
| CPP | 2344 → 2036 (-308) | 691 → 383 (-308) | 264 → 116 (-148) | 264 → 116 (-148) |
| BOTH | 2616 → 2036 (-580) | 963 → 383 (-580) | 356 → 116 (-240) | 356 → 116 (-240) |

| API | Test | CPU ns before | CPU ns after | CPU change | Q1 … Q3 | Faster pairs | Wall time ns before → after |
|---|---|---:|---:|---:|---:|---:|---:|
| C | access | 0.290 | 0.321 | +10.5% | +8.1% … +14.5% | 0/21 | 0.290 → 0.321 |
| C | random | 1.441 | 1.049 | -27.9% | -28.6% … -25.7% | 21/21 | 1.442 → 1.049 |
| C | length | 4.526 | 0.589 | -86.9% | -87.1% … -86.6% | 21/21 | 4.526 → 0.589 |
| C | scan | 43.770 | 43.737 | +0.7% | -2.3% … +2.2% | 10/21 | 43.781 → 43.747 |
| CPP | access | 0.389 | 0.340 | -13.3% | -16.9% … -9.3% | 20/21 | 0.390 → 0.341 |
| CPP | random | 2.283 | 1.234 | -46.3% | -47.9% … -44.9% | 21/21 | 2.284 → 1.235 |
| CPP | length | 0.349 | 0.616 | +75.3% | +63.6% … +91.3% | 0/21 | 0.349 → 0.616 |
| CPP | scan | 43.774 | 43.724 | -0.6% | -1.9% … +1.8% | 13/21 | 43.786 → 43.737 |
| BOTH | access | 0.385 | 0.329 | -13.1% | -15.8% … -10.0% | 20/21 | 0.385 → 0.329 |
| BOTH | random | 2.019 | 1.097 | -46.2% | -47.4% … -44.2% | 21/21 | 2.020 → 1.097 |
| BOTH | length | 2.614 | 0.604 | -76.5% | -77.3% … -76.2% | 21/21 | 2.614 → 0.604 |
| BOTH | scan | 43.370 | 43.547 | +0.1% | -0.6% … +1.3% | 8/21 | 43.377 → 43.556 |

## Protocol and reproduction

| Host | Processor | Linux | GCC/G++ | Logical CPU |
|---|---|---|---|---:|
| Linux host A | Core i5 M 580 | 7.0.0-44-generic | 13.3.0 | 3 |
| Linux host B | Core i7-8565U | 6.18.58.1-microsoft-standard-WSL2 | 15.2.0 | 2 |

Both hosts ran on x86-64; Linux host B ran under WSL2. Model versions
come from commits `31a59e0` and `6e5e95a`. The driver retrieves files from
local Git history. It compiles C11 and C++23 separately with
`-O3 -fPIE -fno-lto` and links with g++ using `-pie -Wl,-z,now`. All six
programs use the same test loops. Programs are built on ext4. Before
measurement, the driver runs fsync, and processes inherit an affinity to
one logical CPU.

The first round warms the system and is discarded. Then 21 rounds of six
fresh processes produce 126 memory observations per computer. The old and
new versions alternate order each round, and API order rotates. Each
process first validates the complete model. Each test has four warm-up
passes per API. `CLOCK_PROCESS_CPUTIME_ID` and `CLOCK_MONOTONIC` cover only
the measurement loops. After testing, the process waits while its parent
reads `/proc/PID/smaps_rollup`. This is one warmed-up snapshot, not a peak
measurement; startup time, network sessions and SQLite are not measured.
Four process rows in the CSV repeat the same memory reading; the script
uses it only once. Checksums and operation counts are compared across
variants and hosts.

Requirements: a full clone containing both commits, Linux with procfs,
Python 3, GCC, G++ with C++23 support and readelf. From the repository root:

```sh
# Point to a local ext4 directory where executables can run.
BENCH_DIR="$HOME" python3 bench/runtime/run.py > local.csv 2> local.log
python3 bench/runtime/summary.py local.csv
# Recreate tables from the published samples.
python3 bench/runtime/summary.py docs/runtime/host-a.csv docs/runtime/host-b.csv
```

Linux host A used `BENCH_DIR=/tmp`; Linux host B used its home directory. CPU
frequency and activity from other processes were not controlled. The hosts
also use different compilers. Compare variants on the same computer.
Separate hardware measurements are needed for MIPS and ARM. Do not
extrapolate x86-64 timing results to QEMU or the target SoC.

[Linux host A samples](https://github.com/JORN-ST/libtrModern/blob/main/docs/runtime/host-a.csv)
· [Linux host B samples](https://github.com/JORN-ST/libtrModern/blob/main/docs/runtime/host-b.csv)
· [Benchmark code](https://github.com/JORN-ST/libtrModern/tree/main/bench/runtime)
