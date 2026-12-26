#!/usr/bin/env bash
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cargo build --manifest-path tools/gen-rs/Cargo.toml --release
for model in FULL MINIMAL GPON ROUTER WIFI; do
  for gen in py rs; do
    cmd=(python3 tools/gen_model.py)
    if [[ $gen == rs ]]; then cmd=(tools/gen-rs/target/release/gen-model); fi
    "${cmd[@]}" model/tr-181-2-14-1-common.xml "$tmp/$gen.h" "$tmp/$gen.c" "$tmp/$gen.hpp" "$model"
  done
  for ext in h hpp c; do cmp "$tmp/py.$ext" "$tmp/rs.$ext"; done
  case "$model" in
    GPON) grep -q 'Device.Optical.Interface' "$tmp/py.c" ;;
    ROUTER) grep -q 'Device.Routing.Router' "$tmp/py.c" ;;
    WIFI) grep -q 'Device.WiFi.SSID' "$tmp/py.c" ;;
    MINIMAL) if grep -q 'Device.WiFi.' "$tmp/py.c"; then exit 1; fi ;;
  esac
  cmake -S . -B "$tmp/$model" -G Ninja -DTRM_PROFILE=EmbeddedSize -DTRM_IPO=OFF \
    -DTRM_MODEL="$model" -DTRM_LEAN_CPP=ON -DTRMODERN_WITH_SQLITE=OFF
  cmake --build "$tmp/$model" --parallel 2
  ctest --test-dir "$tmp/$model" --no-tests=error --output-on-failure
done
