# Changelog — Rust branch

## 0.2.1 — native Rust port (2026-12-27)
- Dedicated Rust branch, keeping C11 and C++23 branches and integration main unchanged.
- Pure Rust no_std runtime, no unsafe, no C/C++ FFI, no runtime dependencies.
- Generate compact TR-181 model directly from canonical XML with FULL, MINIMAL, GPON, ROUTER, WIFI profiles; retain 8-byte descriptors and exact binary lookup.
- Native bounded CWMP parser and InformResponse generator with caller-owned buffers and borrowed parameter slices.
- 667 C reference codec fixtures, exact model profile hashes, arbitrary-byte regression and QEMU tests.
- Fix #14: reject XML-illegal ASCII controls even inside comments and IDs. Two explicit stricter cases versus the C snapshot.
- Cargo formatting and Clippy, native tests, static ARM64 Linux QEMU tests and Cortex-M4 compile-only CI.

C/C++ project history is maintained in the [C branch changelog](https://github.com/JORN-ST/libtrModern/blob/c/CHANGELOG.md). SQLite backup and full session behavior are not part of this initial Rust port.
