#!/usr/bin/env bash
# Build exact revisions independently, then alternate measurement order.
set -euo pipefail
if [ "$#" -ne 3 ]; then
    echo "Usage: $0 BEFORE_REV AFTER_REV OUTPUT_DIRECTORY" >&2
    exit 2
fi
before=$(git rev-parse --verify "$1^{commit}")
after=$(git rev-parse --verify "$2^{commit}")
mkdir -p "$3"
out=$(cd "$3" && pwd)
for f in before-{1,2,3}.csv after-{1,2,3}.csv metadata.txt; do
    if [ -e "$out/$f" ]; then echo "Refusing to overwrite $out/$f" >&2; exit 2; fi
done
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
for label in before after; do
    mkdir "$work/$label"
    rev=$before
    if [ "$label" = after ]; then rev=$after; fi
    git archive "$rev" | tar -x -C "$work/$label"
    (
        cd "$work/$label"
        CARGO_TARGET_DIR="$work/$label/target" cargo build --locked --release --example alloc_compare --features alloc
    )
done
{
    printf 'before=%s\nafter=%s\n' "$before" "$after"
    rustc -Vv
    uname -smr
    if command -v lscpu >/dev/null; then
        LC_ALL=C lscpu | grep -E '^Architecture:|^CPU\(s\):|^Model name:|^Core\(s\) per socket:|^Thread\(s\) per core:' || true
    fi
} > "$out/metadata.txt"
for round in 1 2 3; do
    if [ "$round" = 2 ]; then order="after before"; else order="before after"; fi
    for label in $order; do
        echo "Round $round: $label"
        "$work/$label/target/release/examples/alloc_compare" > "$out/$label-$round.csv"
    done
done
echo "Raw results: $out"
