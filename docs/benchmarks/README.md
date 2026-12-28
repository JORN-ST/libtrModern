# Static vs alloc: measured storage trade-offs

**Later optimization:** [allocation reuse before/after benchmark (issue #21)](OPTIMIZATION.md). The measurements below are the original issue #15 baseline.

![Measured fixed-capacity vs alloc memory and latency](physical-x86_64.svg)

**Source:** physical x86-64 PC, Intel Core i5 M 580 @ 2.67 GHz, two cores/four
hardware threads, Linux Mint 22.3, kernel 7.0.0-44-generic. Rust 1.101.0
(LLVM 23.1.8), Cargo release profile opt-level=s, LTO, codegen-units=1.
Tested implementation: [eba3cd8](https://github.com/JORN-ST/libtrModern/commit/eba3cd87689bc6d86c07c7a8551ec5d3f9f1e3ba), 2026-12-27.
Single-thread synthetic benchmark; no CPU pinning/frequency control. Each point
is the median of seven timed 100,000-update/get-pair batches after warm-up;
order alternates. Results are not a physical ONT/ARM performance claim.

## Representative measurements

| Resident entries | Value bytes | Fixed storage | Heap-backed storage* | Memory delta | Fixed ns/pair | Alloc ns/pair |
|---:|---:|---:|---:|---:|---:|---:|
| 0 | either | 9,224 B | 56 B | −99.4% | — | — |
| 8 | 16 | 9,224 B | 440 B | −95.2% | 46.09 | 78.96 |
| 32 | 16 | 9,224 B | 1,592 B | −82.7% | 59.52 | 94.73 |
| 64 | 16 | 9,224 B | 3,128 B | −66.1% | 67.04 | 101.00 |
| 8 | 128 | 9,224 B | 1,336 B | −85.5% | 51.69 | 81.77 |
| 32 | 128 | 9,224 B | 5,176 B | −43.9% | 66.75 | 95.29 |
| 64 | 128 | 9,224 B | 10,296 B | +11.6% | 75.42 | 104.35 |

*Inline structure plus reserved vector/string capacity, excluding allocator
overhead, transient copies and common static model/codec. Not RSS or a hard
heap bound. The fixed store is an illustrative sorted inline store with 64
slots, maximum 128 bytes each, index and length metadata; it is not the previous
heapless library's runtime API. Both variants have equivalent slot/item limits
in this experiment.

**Interpretation:** allocation is valuable when runtime values are sparse or
short. At full occupancy with maximum-sized strings, per-entry metadata makes
the dynamic variant larger, even before allocator overhead. The fixed reference
is faster in this run because it copies into an already-reserved buffer; the
alloc implementation intentionally uses fallible replacement allocations to
preserve previous state on failure. This trade-off supports offering both
deployment modes rather than treating allocation as universally superior.

## Verification

- Physical Linux: 125/125 test functions across five profiles and two modes.
- Development Linux/WSL2: 125/125 test functions; ARM64 QEMU: 25/25.
- Cortex-M4 MINIMAL: both modes compile as rlib (not hardware execution).
- Initial [GitHub CI](https://github.com/JORN-ST/libtrModern/actions/runs/52087908348): 3/3 successful jobs.
- [Raw physical CSV](physical-x86_64.csv), [benchmark source](../../examples/alloc_compare.rs),
  [plot generator](../../scripts/plot-alloc.py), [allocation design and methodology](../ALLOC.md).

```bash
cargo run --locked --release --example alloc_compare --features alloc > comparison.csv
python3 scripts/plot-alloc.py comparison.csv comparison.svg --subtitle "Your physical CPU"
```

GitHub Actions also generates an informational CSV/SVG artifact for each run,
without a timing pass/fail threshold on shared virtual machines.
