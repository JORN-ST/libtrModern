# How to build native Rust libtrModern

## Requirements
Rust stable, Cargo and Git. For formatting/lint: rustfmt and Clippy. The Rust runtime is dependency-free and no_std; build-host SHA-256 and test-only dependencies are in Cargo.lock. No C compiler, CMake, SQLite or proprietary SDK is needed for the native Rust library.

```bash
git clone --branch rust --single-branch https://github.com/JORN-ST/libtrModern.git
cd libtrModern
cargo build --locked --release
cargo test --locked
cargo fmt --check
cargo clippy --locked --all-targets -- -D warnings
```

Output is a Rust `rlib` (static linkage into a downstream Rust executable), not a C-ABI shared library. Downstream executables choose their target, linker and CRT policy independently.

## Profiles
FULL is the default. Select exactly one reduced model profile:
```bash
cargo build --locked --release --features profile-gpon
cargo test --locked --features profile-gpon
```
The build script rejects conflicting profiles. The selected compact descriptor table and byte pool are generated from the same XML at build time.

## AArch64 Linux musl under QEMU
```bash
rustup target add aarch64-unknown-linux-musl
# qemu-aarch64 must be available; optionally set QEMU_BIN to an existing executable.
bash scripts/test-aarch64.sh
```
This uses the Rust-provided linker and musl target runtime for the test executable. The library itself remains no_std. The script runs the seven-test suite in QEMU and builds a release rlib, not actual ARM hardware timing.

## Cortex-M4 bare-metal
```bash
rustup target add thumbv7em-none-eabihf
cargo build --locked --release --target thumbv7em-none-eabihf --features profile-minimal
```
Compile-only. This does not produce a flashed firmware, hardware integration or test physical MCU throughput.

## Complete local CI
```bash
bash scripts/rust-ci.sh
```
Runs formatting, Clippy, native tests, all five profile builds, release build and the normal dependency tree. Hosted CI adds ARM64 QEMU and bare-metal compile-only jobs.
