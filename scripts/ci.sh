#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."

build_test() {
  local dir=$1 cc=$2 cxx=$3
  shift 3
  cmake -S . -B "$dir" -G Ninja -DCMAKE_C_COMPILER="$cc" -DCMAKE_CXX_COMPILER="$cxx" "$@"
  cmake --build "$dir"
  ctest --test-dir "$dir" --output-on-failure
}

if [[ ${1:-} != --generators-only ]]; then
  build_test build-gcc "${GCC:-gcc}" "${GXX:-g++}"
  build_test build-clang "${CLANG:-clang}" "${CLANGXX:-clang++}"
  flags="-fsanitize=address,undefined -fno-sanitize-recover=all"
  build_test build-san "${CLANG:-clang}" "${CLANGXX:-clang++}" \
    -DCMAKE_C_FLAGS="$flags" -DCMAKE_CXX_FLAGS="$flags" -DCMAKE_EXE_LINKER_FLAGS="$flags"
  ./build-gcc/bench_session
fi

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
echo "== golden test generatorow Python vs Rust =="
export PATH="$HOME/.cargo/bin:$PATH"
python3 tools/gen_model.py model/tr-181-2-14-1-common.xml "$tmp"/model_py.h "$tmp"/model_py.c "$tmp"/model_py.hpp
(cd tools/gen-rs && cargo build --release -q)
./tools/gen-rs/target/release/gen-model model/tr-181-2-14-1-common.xml "$tmp"/model_rs.h "$tmp"/model_rs.c "$tmp"/model_rs.hpp
grep -v 'model sha256' "$tmp"/model_py.h > "$tmp"/py.h; grep -v 'model sha256' "$tmp"/model_rs.h > "$tmp"/rs.h
diff "$tmp"/py.h "$tmp"/rs.h
grep -v 'model sha256' "$tmp"/model_py.c > "$tmp"/py.c; grep -v 'model sha256' "$tmp"/model_rs.c > "$tmp"/rs.c
diff "$tmp"/py.c "$tmp"/rs.c
grep -v 'model sha256' "$tmp"/model_py.hpp > "$tmp"/py.hpp; grep -v 'model sha256' "$tmp"/model_rs.hpp > "$tmp"/rs.hpp
diff "$tmp"/py.hpp "$tmp"/rs.hpp
echo "GOLDEN OK"
echo "== test starszego modelu 2.13 =="
python3 tests/test_old_model.py
echo "CI PASS"
