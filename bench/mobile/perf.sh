#!/usr/bin/env bash
set -euo pipefail
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
cc -std=c11 -O3 -Iinclude -c src/model_generated.c -o "$out/model.o"
case "$1" in
  c) cc -std=c11 -O3 -Iinclude bench/mobile/lookup.c "$out/model.o" -o "$out/run" ;;
  cpp) c++ -std=c++23 -O3 -Iinclude -x c++ bench/mobile/lookup.c -x none "$out/model.o" -o "$out/run" ;;
  *) exit 2 ;;
esac
"$out/run" > "$1.txt"
python3 - "$1.txt" <<'PY'
import statistics, sys
rows = [line.split() for line in open(sys.argv[1])]
med = []
for mode in ('0', '1'):
    times = sorted(float(t) for _, m, t in rows if m == mode)
    if len(times) != 40 or times[0] <= 0:
        sys.exit("Invalid series")
    med.append(statistics.median(times))
    print(f"{['Linear','Direct'][int(mode)]}  median {med[-1]:.2f} µs, P95 {times[37]:.2f} µs per 3832 hits")
print(f"Speedup {med[0]/med[1]:.2f}x")
if med[1] >= med[0]:
    sys.exit("Direct search lost its median advantage")
PY
