#!/usr/bin/env bash
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
base=31a59e07217eb6ab4f34db38f69f5915eb63bc09
git archive "$base" include/libtrModern/model_generated.{h,hpp} src/model_generated.c | tar -x -C "$tmp"
cat >"$tmp/use.cpp" <<'CPP'
#include "libtrModern/model_generated.hpp"
extern "C" const char* path_at(size_t i) { return trmodern::kParams[i].path.data(); }
extern "C" const char* type_at(size_t i) { return trmodern::kParams[i].type.data(); }
CPP
cat >"$tmp/use.c" <<'C'
#include "libtrModern/model_generated.h"
const char *type_c(size_t i) {
#ifdef TRM_POOL_BYTES
    return trm_param_type(i);
#else
    return trm_params[i].type;
#endif
}
C
echo target,variant,api,rodata,relro,total
for t in mipsel-linux-gnueabihf arm-linux-gnueabihf aarch64-linux-gnu x86_64-linux-gnu; do
  for variant in old new; do
    src=.
    if [[ $variant == old ]]; then src=$tmp; fi
    zig cc -target "$t" -O2 -g0 -fPIC -I"$src/include" -std=c11 -c "$src/src/model_generated.c" -o "$tmp/model.o"
    zig cc -target "$t" -O2 -g0 -fPIC -I"$src/include" -std=c11 -c "$tmp/use.c" -o "$tmp/c.o"
    zig c++ -target "$t" -O2 -g0 -fPIC -I"$src/include" -std=c++23 -c "$tmp/use.cpp" -o "$tmp/cpp.o"
    for api in c cpp both; do
      set --
      if [[ $api != cpp || $variant == new ]]; then set -- "$@" "$tmp/model.o"; fi
      if [[ $api != cpp ]]; then set -- "$@" "$tmp/c.o"; fi
      if [[ $api != c ]]; then set -- "$@" "$tmp/cpp.o"; fi
      ld.lld -shared --no-undefined "$@" -o "$tmp/model.so"
      size -A "$tmp/model.so" | awk -v label="$t,$variant,$api" '
        $1==".rodata" {r=$2} $1==".data.rel.ro" {d=$2}
        END{if(r<180000) exit 1; print label "," r "," d+0 "," r+d}'
    done
  done
done
