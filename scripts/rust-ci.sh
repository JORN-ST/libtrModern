#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
cargo fmt --check
for feature in "" alloc; do
    echo "FULL feature=${feature:-heapless}"
    cargo clippy --locked --all-targets --features "$feature" -- -D warnings
    cargo test --locked --features "$feature" -- --nocapture
    cargo build --locked --release --features "$feature"
    for profile in minimal gpon router wifi; do
        features="profile-$profile${feature:+,$feature}"
        echo "PROFILE $features"
        cargo test --locked --features "$features"
    done
    cargo tree --locked -e normal --features "$feature"
done
