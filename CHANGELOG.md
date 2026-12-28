# Changelog — Rust branch

## Unreleased — allocation reuse (issue #21)
- Reuse owned String capacity on equal-sized, shorter and previously reserved updates; only grow with fallible reserve before mutating data.
- Add actual allocator fault-injection tests for zero-allocation reuse, rollback on growth failure and budget rejection. Document retained capacity trade-off.
- Measured physical Linux update/get latency reductions of 22.2–47.9% (all ten populated workloads); same initial-fill reserved capacity. WSL2 corroborates with 17.8–36.1% lower latency. Publish raw runs and graphs.

## Unreleased — optional allocation (issue #15)
- New `rust-alloc` branch with additive `alloc` Cargo feature (disabled by default).
- Bounded sparse value store with access checks, owned RPC FIFO and ID correlation.
- Checked arithmetic and fallible allocation; no production unsafe code or std dependency.
- Preserve static model and borrowed codec, verify all profiles in both modes.
- Test real allocation failure, rollback, access, capacity, FIFO, session reset and repeated operation; expand ARM64 QEMU and Cortex-M4 build matrix.
- Add benchmark example, SVG plotting script and detailed allocation architecture, including memory budget limitations.
- Publish physical Linux CSV and comparison charts; generate benchmark artifacts in GitHub CI.

## 0.2.1 — native Rust port (2026-12-27)
- Dedicated Rust branch, keeping C11 and C++23 branches and integration main unchanged.
- Pure Rust no_std runtime, no unsafe, no C/C++ FFI, no runtime dependencies.
- Generate compact TR-181 model directly from canonical XML with FULL, MINIMAL, GPON, ROUTER, WIFI profiles; retain 8-byte descriptors and exact binary lookup.
- Native bounded CWMP parser and InformResponse generator with caller-owned buffers and borrowed parameter slices.
- 667 C reference codec fixtures, exact model profile hashes, arbitrary-byte regression and QEMU tests.
- Fix #14: reject XML-illegal ASCII controls even inside comments and IDs. Two explicit stricter cases versus the C snapshot.
- Cargo formatting and Clippy, native tests, static ARM64 Linux QEMU tests and Cortex-M4 compile-only CI.

C/C++ project history is maintained in the [C branch changelog](https://github.com/JORN-ST/libtrModern/blob/c/CHANGELOG.md). SQLite backup and full session behavior are not part of this initial Rust port.
