# TR-181 lookup on Motorola moto e15

For 256 names in four RPCs, direct binary search took **295.69 µs** (median),
**8.31×** faster than the experimental linear scan and **1.29×** faster
than the sorted uint16_t index prototype. The earlier two-way pilot gave
6.83× for the prototype. The charts use only the subsequent three-way run.
These are algorithm comparisons, not a speedup of an existing network service.

![Speedup by request size](speedup.svg)

![Median and P95 in microseconds, pale extensions show P95](latency.svg)

| Names/RPC | Linear µs | Index µs | Direct µs | Direct P95 µs | Linear / direct |
|---:|---:|---:|---:|---:|---:|
|1|2734.27|727.31|577.08|710.23|4.74×|
|8|2538.73|434.23|331.38|450.69|7.66×|
|32|2488.96|390.38|302.42|362.15|8.23×|
|64|2458.62|382.73|295.69|368.54|8.31×|

## API and memory

Both generators already sort paths. The C11 function in libtrModern/lookup.h
compares borrowed slices directly against the descriptor table in O(log N)
comparisons. No allocation, startup sorting or extra index storage is needed.
The 7,664 B saving is relative to the prototype only. Its initial sort took
764.62 µs once, outside the timing loop. No RSS measurement was performed.

~~~c
size_t id = trm_param_find(msg.names[i], msg.name_lens[i]);
if (id != SIZE_MAX) { /* use trm_params[id] */ }
~~~

C++23 callers can use trmodern::find_param(std::string_view) from
libtrModern/lookup.hpp. Both return SIZE_MAX on a miss. Match case and
literal {i} exactly. Normalize runtime instance numbers separately.
Use IDs only with the same model profile. Parsing alone does not call lookup.

## Reproduce

Termux, Android ARMv7 32-bit, Clang 21.1.8, full model at 747e35e plus
the new header. From the repository root run

~~~sh
clang -std=c11 -O3 -Iinclude -c src/codec.c src/model_generated.c
clang++ -std=c++20 -O3 -Iinclude bench/mobile/main.cpp codec.o model_generated.o -o mobile
./mobile > local.txt
python3 bench/mobile/report.py
~~~

The script regenerates the figures from [the archived trace](moto-e15.txt).
Rows after the first line give round, method (0 linear, 1 index, 2 direct),
names/RPC, total XML bytes and elapsed µs. Each sample parses synthetic
GetParameterValues envelopes and checks all 256 IDs, selected as
(101 + 997 × i) mod 3832. The order rotates across 12 configurations.
12 warmup rounds precede 120 measured rounds. P95 uses nearest rank.
XML construction, transport, device I/O and SQLite are excluded.
Single phone, repeated hits, no CPU pinning or frequency controls.
Results may vary with scheduling and thermal state.

## CI

Run bash bench/mobile/perf.sh c or bash bench/mobile/perf.sh cpp.
Actions benchmarks lookup alone over all 3,832 successful hits per round,
alternates order, discards four warmups and saves 40 samples per method
plus runner details. Incorrect IDs or a direct median no faster than linear
fail the job. The gate compares algorithms within one job, not historical
performance across different runners.
