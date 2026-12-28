# Rust branch roadmap

## 0.2.1 — parity foundation
- [x] Compact generated native Rust model and all five profiles.
- [x] Bounded allocation-free native Rust CWMP codec.
- [x] Exact model hashes and C-derived codec fixtures.
- [x] Native, AArch64 QEMU and Cortex-M4 compile checks.
- [x] Reject invalid XML controls and add regression coverage.

## 0.3 — protocol and state
- [x] Optional no_std + alloc bounded value store, FIFO and ID correlation (issue #15, rust-alloc branch).
- [x] Reuse allocated String capacity for bounded value updates and measure before/after (issue #21).
- [ ] Evaluate caller-supplied fixed-capacity runtime store for heapless systems and measurement-driven optimization.
- [ ] Extend the codec to complete supported CWMP request/response semantics and explicit session-state validation.
- [ ] Add robust XML namespace/type semantics as a versioned behavior change.
- [ ] Portable seeded fuzzing/property tests and corpus tracking.

## 0.4 — measurement and integration
- [ ] Benchmark C, C++ and native Rust on the same host/compiler settings and report median/P95, memory, code size and stack.
- [ ] Verify additional supported embedded Rust targets where standard libraries and toolchains exist.
- [ ] Migrate ont-simulator to consume the native Rust crate after parity and API review.
- [ ] Evaluate optional backup support behind a feature without changing the no_std core.
