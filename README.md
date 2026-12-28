# libtrModern — native Rust

[![Rust CI](https://github.com/JORN-ST/libtrModern/actions/workflows/ci.yml/badge.svg?branch=rust-alloc)](https://github.com/JORN-ST/libtrModern/actions?query=branch%3Arust-alloc)

Pure Rust implementation of the compact TR-181 data model and bounded CWMP SOAP codec. This branch is independent of the C11 and C++23 implementation branches:
- [C11](https://github.com/JORN-ST/libtrModern/tree/c)
- [C++23](https://github.com/JORN-ST/libtrModern/tree/cpp)
- [Rust (heapless baseline)](https://github.com/JORN-ST/libtrModern/tree/rust)
- [Rust with optional allocation](https://github.com/JORN-ST/libtrModern/tree/rust-alloc) (this branch)
- [Integration/main](https://github.com/JORN-ST/libtrModern/tree/main)

## Why native Rust?

Portability and memory safety without FFI, C/C++ toolchains, a mandatory runtime heap, or external runtime dependencies. The Rust library is `#![no_std]` and forbids unsafe code. Cargo compiles and statically links the library into Rust consumers. Build-time generation uses the same canonical TR-181 XML and deterministic compact descriptors as the C and C++ branches.

## Build and test

```bash
git clone --branch rust-alloc --single-branch https://github.com/JORN-ST/libtrModern.git
cd libtrModern
cargo test --locked
cargo build --locked --release
bash scripts/rust-ci.sh
```

Choose one optional Cargo feature: `profile-minimal`, `profile-gpon`, `profile-router` or `profile-wifi`. With no profile feature, FULL is generated (3,832 parameters). Profiles are mutually exclusive.

```rust
use libtrmodern::{model, codec};
let index = model::find(b"Device.DeviceInfo.Manufacturer").unwrap();
assert_eq!(model::path(index), Some("Device.DeviceInfo.Manufacturer"));
let mut output = [0u8; 1024];
let size = codec::write_inform_response(&mut output, Some(b"42")).unwrap();
let parsed = codec::parse(&output[..size]).unwrap();
assert_eq!(parsed.id(), b"42");
```

## Optional dynamic allocation (issue #15)

The default remains heapless; `--features alloc` enables sparse, owned runtime state
with configurable entry/item/payload limits and fallible allocation. Existing value buffers are reused when capacity suffices (issue #21). Model and SOAP
codec remain static/borrowed. No `std` or external runtime dependencies.

```bash
cargo test --locked --features alloc,profile-gpon
cargo run --release --example alloc_compare --features alloc
```

[Allocation architecture, usage and caveats](docs/ALLOC.md) · [Benchmark and graphs](docs/benchmarks/README.md) · [Allocation reuse performance](docs/benchmarks/OPTIMIZATION.md)

## Validation

- 5 model profiles match compact C baseline hashes and lookup semantics.
- 667 C-derived codec cases: 665 match exactly; 2 intentionally reject invalid XML control bytes accepted by the C baseline (issue #14).
- 10,000 deterministic arbitrary-byte inputs exercised without panic.
- Native Linux tests and ARM64 musl QEMU tests; Cortex-M4 bare-metal compile-only check for the minimal model.
- Optional alloc tests include real allocation-failure injection and bounded runtime operations; full CWMP session behavior is not claimed. No claims of complete XML namespace validation, physical ONT hardware support or SQLite backup parity.

[How to build](HOW_TO_BUILD.md) · [Architecture](docs/ARCHITECTURE.md) · [Validation](docs/VALIDATION.md) · [Roadmap](ROADMAP.md) · [Changelog](CHANGELOG.md)
