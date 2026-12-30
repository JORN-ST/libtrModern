# libtrModern on Embedded Linux: Build Profiles, Tests and Measurements

## Quick start

For a new ONT image, start with Release and EmbeddedSize. Compare them on
the target hardware using the same model and libraries. Changing the model
scope is a separate decision and may remove parameters required by the ACS.

```sh
cmake --preset EmbeddedSize -DTRM_MODEL=GPON -DTRM_LEAN_CPP=ON
cmake --build --preset EmbeddedSize --parallel 2
ctest --preset EmbeddedSize --output-on-failure
```

Presets require CMake 3.20+, Ninja, and C11 and C++23 compilers with
`std::expected` support. Each preset writes its own cache under
`build/profiles`. For a different ABI, model or option set, use a separate
`-B` build directory. Do not combine a preset with an independent
`CMAKE_BUILD_TYPE`. `TRM_PROFILE` selects project target flags. Invoking
CMake without a preset retains `TRM_PROFILE=SDK` by default, so setting
`CMAKE_BUILD_TYPE=Release` alone does not enable the Release policy
described below. Presets do not define `NDEBUG` globally.

| Preset | Optimization | IPO by default | Purpose |
|---|---|---|---|
| Debug | `-Og -g3` | Off | Debugging and value inspection |
| Release | `-O2 -g1` | On | Reference profile |
| EmbeddedSize | `-Os -g1` | On | Constrained Flash and instruction cache |
| EmbeddedMinimal | `-Oz -g1` | On | Evaluate the smallest code |
| Performance | `-O3 -g1` | On | Measure aggressive optimization trade-offs |
| StackAnalysis | `-O2 -g3` | Off | GCC reports and stack-frame budgets |
| Analyzer | `-O2 -g3` | Off | GCC `-fanalyzer` for project C code |
| Sanitizer | `-O1 -g3` | Off | ASan and UBSan; stop on error |
| ThreadSanitizer | `-O1 -g3` | Off | Separate TSan and four-thread test |

Keep diagnostic variants out of production images. Both sanitizer presets
preserve the frame pointer and disable tail-call optimization. TSan runs
parallel response writes, parsing with separate buffers and reads of the
shared table. It does not simulate concurrent SQLite access. ASan and TSan
run separately. Keep full debug symbols with a build identifier outside
the image for diagnostics. The stripped file in the experiment is a copy;
symbols are not removed from developer objects.

## What the flags control

- `-ffunction-sections -fdata-sections` and `-Wl,--gc-sections` allow
  unreachable sections to be removed. They do not remove individual
  parameters inside a shared table; use `TRM_MODEL` for that.
- `TRM_IPO=AUTO` enables interprocedural optimization in four production
  profiles. CMake checks IPO support for C and C++ and selects compilation,
  archiving and linking flags. Configuration fails if support is missing.
  Set `TRM_IPO=OFF` if the plugin is unavailable. An LTO archive requires
  a matching toolchain at final link time. The size of an `.a` containing
  intermediate code does not predict firmware size.
- Outside SDK, `-fstack-protector-strong` and default `-D_FORTIFY_SOURCE=2`
  are enabled. `TRM_FORTIFY=3` requires compatible headers and libc. A
  value of 0 retains settings imposed externally. The checks that can be
  applied depend on the function and known buffer sizes. Do not assume
  older vendor SDKs support the full GNU option set.
- Programs use `-fPIE -pie`. CMake selects PIC for SHARED libraries.
  Linking enables RELRO, NOW, noexecstack, as-needed and build-id. NOW
  moves symbol resolution to startup. The matrix checks PIE, GNU_RELRO,
  NOW, GNU_STACK and Build ID with readelf. With static integration, the
  final application determines these properties.
- `-Wall -Wextra` and, by default, `-Werror` apply to the project.
  `TRM_WERROR=OFF` leaves warnings visible for external SDKs; CI treats
  them as errors. Project libraries in these profiles check formats,
  format arguments, shadowing, undefined macros and VLAs. C adds prototype
  checks; C++ adds non-virtual destructor and virtual-function hiding checks.
- `TRM_LEAN_CPP=ON` adds `-fno-exceptions -fno-rtti` only to the wrapper.
  This variant is optional. Vectors and strings may still allocate.
  `std::expected` represents codec errors; it does not guarantee recovery
  from every allocation failure. Check the application's OOM policy before
  enabling this variant. For deterministic operation without heap use, use
  the C codec.

## Stack and working memory

```sh
cmake --preset StackAnalysis
cmake --build --preset StackAnalysis
python3 scripts/check-stack.py build/profiles/StackAnalysis
```

GCC uses `-fstack-usage -Wstack-usage=2048 -Wframe-larger-than=1024`.
The `.su` check requires the parser, serializer and SQLite write paths to
be present. It rejects unbounded dynamic frames and budget violations.
These limits are project budgets, not TR-069 requirements.

| Function | `.su` budget | Linux host B, GCC 15.2, x86-64 |
|---|---:|---:|
| `trm_codec_parse` | 1024 B | 672 B |
| `trm_codec_write_inform_response` | 512 B | 80 B |
| `trm_backup_save` | 1024 B | 96 B |
| `trm_param_path` and `trm_param_type` | 128 B each | Inlined into caller |
| `trmodern::parse` | 2048 B | 64 B |
| `trmodern::parse_with_workspace` | 2048 B | 176 B |
| `trmodern::write_inform_response` | 2048 B | 912 B |

Previous C++ frames were 1,280 B for parse and 1,168 B for response
writing. The default parse now creates a temporary `trm_message_t` on the
heap with `nothrow`, and returns an error if that allocation fails. To
avoid this extra allocation, keep `trm_message_t` in the session context
and call `trmodern::parse_with_workspace(xml, session.scratch)`. Do not
share the buffer between concurrent calls. Names still refer to the input
XML. Response writing uses 768 B of stack, with a test expanding 63
characters into six-byte entities.

The frame report does not sum nested calls or system-library stack usage.
When selecting a thread stack, account for the parser, wrapper, allocator,
SQLite and signal handling. Validate maximum use under load on the device.

## Device:2.14 data profiles

`TRM_MODEL` is independent of optimization. `FULL` is the default.
Subsets are generated in the build directory during configuration when
Python 3 is available. Python and Rust share the prefixes in
`tools/model-profiles.txt`. Every subset includes DeviceInfo and
ManagementServer.

| Profile | Additional scope | Records | Table and path pool |
|---|---|---:|---:|
| FULL | Entire model | 3832 | 212,473 B |
| GPON | Optical, Ethernet, IP, Bridging | 447 | 24,597 B |
| ROUTER | IP, Routing, NAT, DHCPv4/v6, Firewall, DNS | 503 | 26,829 B |
| WIFI | WiFi | 344 | 18,805 B |
| MINIMAL | Shared base only | 78 | 4,373 B |

These are sums of 8 B per record and the path pool, excluding alignment,
code and values. The names are example filters. GPON does not implement
OMCI or vendor extensions. Verify operator requirements and object
dependencies. Use headers generated for exactly the same profile as the
library. Indices differ between profiles. The SQLite copy records the
selected set and replaces previous records when saved. Use a separate
database to test subsets. `TRMODERN_WITH_SQLITE=OFF` removes the module,
its wrapper and two SQLite-dependent tests from that configuration. CI
continues to test the full path.

## CPU, ABI and OpenWrt

For an OpenWrt package, use the SDK, its toolchain file and
`include/cmake.mk`. Retain `TARGET_CFLAGS`, `TARGET_CXXFLAGS`,
`TARGET_CPPFLAGS` and `TARGET_LDFLAGS` supplied by the SDK. Example recipe
fragment with Python on the host:

```make
CMAKE_OPTIONS += -DTRM_PROFILE=SDK -DTRM_MODEL=GPON \
                 -DTRM_IPO=OFF -DTRMODERN_WITH_SQLITE=OFF
```

`TRM_IPO=OFF` prevents the project from adding IPO; it does not remove an
external `-flto`. The SDK profile does not inject optimization, ABI or
hardening flags. Check verbose commands and the firmware ELF output. The
project requires C++23 support to build the wrapper. If only the C library
is needed, build the `trmodern` target. CMake configuration still requires
a C++ compiler.

An optional `cmake/LinuxCross.cmake` is available for standalone GCC
(CMake 3.24+). Omitting `TRM_CPU` preserves compiler defaults.

```sh
cmake -S . -B build/mips -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=cmake/LinuxCross.cmake -DTRM_TRIPLE=mipsel-linux-gnu \
  -DTRM_CPU=mips32r2 -DTRM_PROFILE=EmbeddedSize -DTRM_MODEL=GPON \
  '-DCMAKE_CROSSCOMPILING_EMULATOR=qemu-mipsel;-L;/usr/mipsel-linux-gnu'
cmake --build build/mips
ctest --test-dir build/mips --output-on-failure
```

| `TRM_TRIPLE` | `TRM_CPU` | Instruction selection |
|---|---|---|
| `mipsel-linux-gnu` or `mips-linux-gnu` | `mips32r2` | `-march=mips32r2 -mabi=32` and `-EL` or `-EB` |
| `arm-linux-gnueabihf` | `cortex-a7` | `-mcpu=cortex-a7 -mfloat-abi=hard -mfpu=neon-vfpv4` |
| `aarch64-linux-gnu` | `cortex-a53` or `cortex-a55` | `-mcpu` for the selected core |
| `aarch64-linux-gnu` | `armv8-a` | `-march=armv8-a` |
| `x86_64-linux-gnu` | `x86-64` | `-march=x86-64 -mtune=generic` |

Choose only a CPU supported by the SoC and operating system. Do not force
soft-float on a hard-float sysroot. For soft-float, use the correct SDK and
compatible libraries. CI checks the toolchains' default ABIs, not every
CPU variant. Distribution images do not use `-march=native` or `-Ofast`.

## Optimization matrix

The Embedded workflow runs on push, pull request and manual dispatch.
Profile jobs also check FORTIFY=3, shared libraries, lean mode and a
configuration without SQLite. The models job compares both generator
implementations and tests every subset. Four independent jobs build eight
FULL-model C-core variants without SQLite: O2, O3, Os and Oz, each with
and without IPO. Each variant runs codec, model and policy tests. The
existing CI workflow continues to test full C and C++ with SQLite under
QEMU.

```sh
python3 scripts/policy-matrix.py native results/native
python3 scripts/policy-matrix.py mipsel-linux-gnu results/mips
bash scripts/test-model-profiles.sh
```

Requirements include GCC with `-Oz` support, binutils, Python 3, taskset,
CMake and Ninja. Cross-compilation also requires the target tools and
sysroot plus qemu-user. `optimization-*` archives contain `matrix.csv`,
`samples.csv`, `compiler.txt` and `.su` reports. StackAnalysis publishes a
separate `stack-analysis` artifact. Cross results include sizes and
functional tests; time and RAM fields are empty because QEMU user-mode
would also measure the emulator.

**Column definitions.** `archive_B` and `shared_B` describe complete C
library files before strip. `stripped_B` is the size of the stripped copy
of the `bench_policy` executable. The `text`, `rodata`, `data`, `bss` and
relocation sections refer to the executable. BSS uses memory but does not
store zeroes in the file. `max_frame_B` is the largest `trm_` entry found
for `codec.c` in GCC reports. With LTO, some functions may disappear or
be inlined.

On the native host, each variant launches ten fresh processes for the
`dlopen` measurement and ten for the benchmark. The first pair is
discarded; the median of the remaining nine is reported. Processes are
bound to one CPU. `dlopen_ns` measures loading the shared object with
`RTLD_NOW`. There is no separate model-initialization function.
`first_scan_ns` measures the first read and length check of every path in
a program statically linked to the core. `lookup_ns` is time per parameter
over 512 sequential passes (path byte and permissions). `soap_ns` covers
parsing one fixed GetParameterValues envelope and checking the response,
repeated 10,000 times. Times come from `CLOCK_MONOTONIC`. RSS, PSS and
Private Dirty are read after the workload from `smaps_rollup`, in KiB.

## Example measurement on Linux host B

GCC 15.2, Linux x86-64 WSL2. [Medians](optimization/matrix.csv) and
[raw samples](optimization/samples.csv) use the same FULL model.

| Optimization | IPO | Stripped executable, B | `.text`, B | SOAP, ns | RSS, KiB |
|---|---|---:|---:|---:|---:|
| Release | OFF | 231624 | 4212 | 443.15 | 2156 |
| Release | ON | 227528 | 3576 | 398.35 | 2156 |
| Performance | OFF | 231624 | 5823 | 361.88 | 2160 |
| Performance | ON | 231624 | 4014 | 375.26 | 2156 |
| EmbeddedSize | OFF | 227528 | 2939 | 577.8 | 2152 |
| EmbeddedSize | ON | 227528 | 2897 | 548.24 | 2152 |
| EmbeddedMinimal | OFF | 227528 | 2927 | 538.5 | 2152 |
| EmbeddedMinimal | ON | 227528 | 2893 | 555.71 | 2156 |

In this series, Release with IPO matched EmbeddedSize and EmbeddedMinimal
in stripped executable size. Performance without IPO had the shortest
parse time. The smallest `.text` section does not guarantee the smallest
file or fastest execution. Results are indicative: fixed variant order,
warmed file cache, variable system load and CPU frequency may affect the
differences. Repeat on the target hardware with real operator traffic
before making an ONT decision.

## Architecture comparison from GitHub Actions

The [32-variant CSV matrix](optimization/ci-matrix.csv) comes from
[run 51995369824](https://github.com/JORN-ST/libtrModern/actions/runs/51995369824)
for commit `5a398e0`. Debian Bookworm, GCC 12.2, FULL model, C core without
SQLite. All 32 variants passed three functional tests. In the CSV,
`native` means an x86-64 runner. Compare changes within one architecture.
The Linux host B results above use a different GCC version.

| Platform | Smallest `.text` | Flags at minimum | Stripped file for those flags | `.text` for `-O2` without IPO |
|---|---:|---|---:|---:|
| MIPS32 LE | 4160 B | `-Os` or `-Oz` with LTO | 263784 B | 5168 B |
| ARMv7 HF | 3360 B | `-Os` or `-Oz` without LTO | 222648 B | 3700 B |
| AArch64 | 3076 B | `-Os` or `-Oz` without LTO | 264160 B | 3396 B |
| x86-64 | 2942 B | `-Oz` with LTO | 227456 B | 3781 B |

**MIPS.** EmbeddedSize with IPO reduced `.text` by 1,008 B (19.5%)
compared with Release without IPO, but the complete stripped file shrank
by only 16 B. In this sample, `-Oz` did not improve on `-Os`. For SoC
validation, start with `-Os` and IPO and compare it with `-O2`.

**ARM.** The smallest code section on both targets was achieved without
LTO. On ARMv7, enabling IPO at `-Os` added 84 B; on AArch64 it added 20 B.
All eight variants had the same stripped file length within each ARM
target. For Flash planning, also compare the final packaged and compressed
image. If model size is the constraint, first evaluate required parameter
prefixes. QEMU results do not determine execution time on hardware.
