# Validation baseline (2026-12-27)

Reference: C branch commit [e82ea9e](https://github.com/JORN-ST/libtrModern/commit/e82ea9e2ad85b62da6e8e978a54d0fe46a8c1505), version 0.2.1.

## Generated model parity

| Profile | Parameters | Pool bytes | Descriptor bytes |
|---|---:|---:|---:|
| FULL | 3832 | 181817 | 30656 |
| MINIMAL | 78 | 3749 | 624 |
| GPON | 447 | 21021 | 3576 |
| ROUTER | 503 | 22805 | 4024 |
| WIFI | 344 | 16053 | 2752 |

Each reference SHA-256 covers the path pool and descriptor records serialized as little-endian u32 offset, little-endian u16 length, u8 access, u8 type. The hashes were derived from the C compact table and verified against the Rust generator on each profile. The canonical XML hash is 4e155835a5cb32b1e7e3a3ecd5ebcaf396a9a279bb2807cbeaefd2d99efa627b. Table plus pool is data only; it is not process RSS or complete binary size.

## Codec comparison

The immutable TSV fixture was produced by compiling the C reference codec on the development host and feeding 667 distinct inputs: all 14 recognized RPC kinds, scope, truncations, malformed XML, entity cases, depth and name limits, and deterministic byte mutations. Each row is input hex plus expected C status/RPC/ID bytes/name count/borrowed names. Rust matches 665/667 exactly. The other two cases (fixture rows 199 and 323) are intentionally rejected because they contain prohibited XML control bytes; this fixes issue #14 rather than changing the C fixture. All cases remain tested. Additional tests cover writer capacity, ID escaping and default input, borrowed names, lookup, and 10,000 arbitrary byte buffers.

## Local verification
- Native five profiles: 7/7 test functions per profile, 35/35 total; golden comparisons are inside these test functions.
- AArch64 Linux musl QEMU: 7/7 test functions PASS, including differential fixtures and FULL model.
- Cortex-M4 target thumbv7em-none-eabihf with MINIMAL: release compilation PASS (not hardware execution).
- Clippy with warnings as errors, format check, native release build and empty normal dependency list PASS.

No timing or physical throughput claims for the parity suite. Hosted CI checks the same tests independently.

## Optional alloc extension (issue #15)

The feature matrix runs seven parity tests in each of five profiles without
alloc and eighteen tests per profile with alloc (seven parity, eight runtime,
two injected allocation failure, one arithmetic overflow). ARM64 QEMU repeats
both FULL modes; Cortex-M4 compiles both MINIMAL release libraries. The test
allocator is test-only and deliberately returns null for allocation/growth.
The runtime rejects over-budget or invalid requests without modifying retained
logical state. See [design](ALLOC.md) and [benchmark methodology](benchmarks/README.md).

Independent physical x86-64 Linux verification of issue #15: 125/125 test
functions, including native Clippy, formatting and release builds. See
[measured memory/latency and raw CSV](benchmarks/README.md).

Issue #21 adds two allocator-injection tests per alloc profile: zero-allocation
updates within capacity, and non-mutating limit rejection; growth failure
is also rechecked. The current matrix has 7 heapless and 20 alloc tests per
profile (135 total native), and 27 FULL tests under ARM64 QEMU. The original
issue #15 counts above describe its historical baseline.

Confirmed physical Linux 135/135, vUbu 135/135, ARM64 QEMU 27/27; both
Cortex-M4 MINIMAL library modes compile. See the [physical benchmark and
CI evidence](benchmarks/OPTIMIZATION.md).
