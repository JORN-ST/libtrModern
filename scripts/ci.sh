#!/bin/bash
# Lokalne CI libtrModern: build GCC+Clang, testy, sanitizery, benchmark
set -e
cd "$(dirname "$0")/.."
echo "== build GCC =="
cmake -S . -B build-gcc -G Ninja -DCMAKE_C_COMPILER=gcc > /dev/null
cmake --build build-gcc
ctest --test-dir build-gcc --output-on-failure
echo "== build Clang =="
cmake -S . -B build-clang -G Ninja -DCMAKE_C_COMPILER=$HOME/compilers/llvm-23.1.8/bin/clang > /dev/null
cmake --build build-clang
ctest --test-dir build-clang --output-on-failure
echo "== sanitizery ASan+UBSan =="
cmake -S . -B build-san -G Ninja -DCMAKE_C_COMPILER=$HOME/compilers/llvm-23.1.8/bin/clang -DCMAKE_C_FLAGS="-fsanitize=address,undefined -fno-sanitize-recover=all" -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address,undefined" > /dev/null
cmake --build build-san
ctest --test-dir build-san --output-on-failure
echo "== benchmark =="
./build-gcc/bench_session
echo "CI PASS"
echo "== golden test generatorow Python vs Rust =="
export PATH="$HOME/.cargo/bin:$PATH"
python3 tools/gen_model.py model/tr-181-2-14-1-common.xml /tmp/model_py.h /tmp/model_py.c /tmp/model_py.hpp
(cd tools/gen-rs && cargo build --release -q)
./tools/gen-rs/target/release/gen-model model/tr-181-2-14-1-common.xml /tmp/model_rs.h /tmp/model_rs.c /tmp/model_rs.hpp
grep -v 'model sha256' /tmp/model_py.h > /tmp/py.h; grep -v 'model sha256' /tmp/model_rs.h > /tmp/rs.h
diff /tmp/py.h /tmp/rs.h
grep -v 'model sha256' /tmp/model_py.c > /tmp/py.c; grep -v 'model sha256' /tmp/model_rs.c > /tmp/rs.c
diff /tmp/py.c /tmp/rs.c
grep -v 'model sha256' /tmp/model_py.hpp > /tmp/py.hpp; grep -v 'model sha256' /tmp/model_rs.hpp > /tmp/rs.hpp
diff /tmp/py.hpp /tmp/rs.hpp
echo "GOLDEN OK"
echo "== test starszego modelu 2.13 =="
python3 tests/test_old_model.py
