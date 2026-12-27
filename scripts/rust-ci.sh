#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
cargo fmt --check
cargo clippy --locked --all-targets -- -D warnings
cargo test --locked -- --nocapture
for profile in minimal gpon router wifi; do
    echo "PROFILE $profile"
    cargo test --locked --features "profile-$profile" --test parity
done
cargo build --locked --release
cargo tree --locked -e normal
