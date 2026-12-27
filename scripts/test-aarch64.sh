#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
runner="${QEMU_BIN:-qemu-aarch64}"
export CARGO_TARGET_AARCH64_UNKNOWN_LINUX_MUSL_RUNNER="$runner"
export CARGO_TARGET_AARCH64_UNKNOWN_LINUX_MUSL_LINKER=rust-lld
export RUSTFLAGS="${RUSTFLAGS:-} -C linker-flavor=ld.lld -C target-feature=+crt-static"
cargo test --locked --target aarch64-unknown-linux-musl -- --nocapture
cargo test --locked --target aarch64-unknown-linux-musl --features alloc -- --nocapture
cargo build --locked --release --target aarch64-unknown-linux-musl
cargo build --locked --release --target aarch64-unknown-linux-musl --features alloc
