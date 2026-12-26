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
for ext in h c hpp; do
  diff "$tmp/model_py.$ext" "$tmp/model_rs.$ext"
done
diff "$tmp/model_py.h" include/libtrModern/model_generated.h
diff "$tmp/model_py.hpp" include/libtrModern/model_generated.hpp
diff "$tmp/model_py.c" src/model_generated.c
echo "GOLDEN OK"
python3 tests/test_generated_model.py
echo "== test starszego modelu 2.13 =="
python3 tests/test_old_model.py
echo "CI PASS"
