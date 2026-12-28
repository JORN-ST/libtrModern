# Allocation-reuse optimization (issue #21)

![Physical x86-64 before/after comparison](alloc-optimization/physical/optimization.svg)

**Result:** on the physical Intel Core i5 M 580 (Linux Mint 22.3, x86-64),
all ten populated workload configurations improved. Median update/get latency
fell by **22.2–47.9%** (1.29–1.92× throughput for this synthetic operation pair).
The independent WSL2 Intel Core i7-8565U run showed 17.8–36.1% lower latency.
No physical ARM/ONT performance claim is made.

## Representative physical-host results

| Entries | Value bytes | Prior alloc (ns/pair) | Reused capacity (ns/pair) | Fixed reference (ns/pair) | Speedup | Latency reduction |
|---:|---:|---:|---:|---:|---:|---:|
| 1 | 16 | 69.86 | 36.41 | 27.28 | 1.92× | 47.9% |
| 8 | 16 | 78.72 | 53.32 | 44.35 | 1.48× | 32.3% |
| 64 | 16 | 101.05 | 78.64 | 68.17 | 1.29× | 22.2% |
| 1 | 128 | 71.61 | 38.61 | 29.46 | 1.85× | 46.1% |
| 8 | 128 | 81.28 | 57.06 | 51.08 | 1.42× | 29.8% |
| 64 | 128 | 105.20 | 80.24 | 75.02 | 1.31× | 23.7% |

For eight 16-byte values the reserved-size estimate is still 440 B, versus
9,224 B in the 64-slot inline reference. Memory estimates for all twelve
initial-fill configurations are unchanged. The fixed reference remains fastest
on this physical machine; optimized alloc narrows the gap substantially.
Capacity retention is **not free memory**: after shrinking a previously large
value the reserved capacity persists until removal/drop or store clear.
These are requested capacities plus inline storage, not RSS or allocator metadata.

## Implementation and safety

Same-size and smaller replacements use the existing String capacity;
larger replacements reserve required growth fallibly before clearing the old
contents. Length/entry/payload checks still precede mutation. The library
remains safe no_std Rust; default heapless build and immutable model/codec
are unchanged. Fault injection demonstrates that equal/shorter and subsequent
regrowth within prior capacity attempt no allocation, and that actual failed
growth preserves the old value, payload and reservation. See
[allocation architecture](../ALLOC.md).

## Reproducibility

- Baseline [220eaee](https://github.com/JORN-ST/libtrModern/commit/220eaee86b088225a9b4add33c138c0a53b523a2).
- Optimized code [01c0901](https://github.com/JORN-ST/libtrModern/commit/01c09013e465ba9dbbae837f43eac394512e7425).
- Rust 1.101.0, LLVM 23.1.8; Cargo release opt-level=s, LTO, codegen-units=1.
- Identical benchmark source in both revisions; physical and WSL2 measured
  separately on 2026-12-28.
- Three per-revision process runs (AB, BA, AB); each point is the median
  of three medians of seven warmed-up 100,000-update/get-pair batches.
  Ten populated configurations, plus empty-store memory measurements.
- Single-thread, no CPU pinning/frequency control. Fixed reference is illustrative,
  not a prior production runtime API.
- Timing measures steady-state same-sized updates, not growth/shrink churn,
  fragmentation or actual protocol throughput.

```bash
bash scripts/benchmark-alloc-revisions.sh 220eaee 01c0901 comparison-runs
python3 scripts/plot-alloc-optimization.py comparison-runs --subtitle "Your physical CPU"
```

[Physical summary CSV](alloc-optimization/physical/summary.csv) ·
[Physical raw runs and metadata](alloc-optimization/physical/) ·
[WSL2 summary CSV](alloc-optimization/wsl/summary.csv) ·
[WSL2 raw runs and metadata](alloc-optimization/wsl/) ·
[WSL2 chart](alloc-optimization/wsl/optimization.svg)

## Verification

- Physical Linux: 135/135 native test functions, Clippy, formatting and release.
- WSL2: 135/135 native, ARM64 QEMU 27/27, Cortex-M4 both MINIMAL modes compile-only.
- [Implementation CI](https://github.com/JORN-ST/libtrModern/actions/runs/52207803938): 3/3 jobs.
- Published summary and chart can be regenerated from raw CSV in CI.
  No speed threshold is enforced on shared CI runners.
