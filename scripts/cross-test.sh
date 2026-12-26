#!/usr/bin/env bash
set -euo pipefail
case "${1:-}" in
  mipsel-linux-gnu|arm-linux-gnueabihf|aarch64-linux-gnu) target=$1 ;;
  *) echo "Expected mipsel-linux-gnu, arm-linux-gnueabihf or aarch64-linux-gnu" >&2; exit 2 ;;
esac
arch=${target%%-*}
src=$(cd "$(dirname "$0")/.." && pwd)
build="$PWD/build-$target"
emu=$(command -v "qemu-$arch")
"$emu" --version
cmake -S "$src" -B "$build" -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug -DCMAKE_SYSTEM_NAME=Linux \
  -DCMAKE_SYSTEM_PROCESSOR="$arch" \
  -DCMAKE_C_COMPILER="$target-gcc" -DCMAKE_CXX_COMPILER="$target-g++" \
  -DCMAKE_CROSSCOMPILING_EMULATOR="$emu;-L;/usr/$target" \
  -DTRMODERN_WITH_SQLITE=ON
cmake --build "$build" --parallel 2
"$target-readelf" -h "$build/test_codec"
ctest --test-dir "$build" --no-tests=error --verbose --timeout 120
