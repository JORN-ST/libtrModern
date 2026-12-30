# libtrModern — C11/C++23 TR-069/TR-181 Device Management Library

![C](https://img.shields.io/badge/C-11-blue) ![C++](https://img.shields.io/badge/C%2B%2B-23-blue) ![CMake](https://img.shields.io/badge/CMake-Ninja-green) ![SQLite](https://img.shields.io/badge/SQLite-3.55-lightgrey) ![Rust](https://img.shields.io/badge/Rust-generator-orange) ![Python](https://img.shields.io/badge/Python-generator-yellow) ![License](https://img.shields.io/badge/License-PolyForm%20Noncommercial-red)


An embedded TR-069/TR-181 device-management library in C11 and C++23. `libtrModern` provides a shared Broadband Forum Device:2.14 data model, a C11 CWMP codec and a C++23 API for gateways, ONTs and ACS integrations.

- Full TR-181 Device:2.14 model generated from Broadband Forum XML:
  3832 parameters, 471 objects, one 30,656-byte descriptor table and a 181,817-byte path pool.
- Generators: Python reference and Rust production, golden test in CI.
- Codec v1: shared allocation-free C parser and C++23 wrapper with borrowed parameter names.
- Backup: SQLite 3.55.0, schema v1. Version 0.2.1, codec 1.
- Tests: CTest + Unity, GCC/Clang, ASan and UBSan. Run `bash scripts/ci.sh`.
- [Project guide](docs/PROJECT.md) and [roadmap](ROADMAP.md).

## Branches and path lookup

[main](https://github.com/JORN-ST/libtrModern/tree/main) integrates both APIs.
[c](https://github.com/JORN-ST/libtrModern/tree/c) defaults to C11 only.
[cpp](https://github.com/JORN-ST/libtrModern/tree/cpp) builds the C++23 wrappers over the C core.
Use a fresh build directory per branch. Set `-DTRM_CPP=OFF` for a C-only toolchain.

[Motorola ARMv7 benchmark, API and raw samples](bench/mobile/README.md) ·
[Performance CI](https://github.com/JORN-ST/libtrModern/actions/workflows/performance.yml)

![TR-181 lookup speedup on Android](bench/mobile/speedup.svg)

## Embedded Linux

[Embedded Linux profiles, model subsets, stack budgets and benchmarks](docs/embedded.md) · [Embedded CI](https://github.com/JORN-ST/libtrModern/actions/workflows/embedded.yml)

Use `cmake --preset Release` for the hardened Linux baseline. Plain CMake
keeps SDK policy. For ONT builds compare EmbeddedSize with Release on the target.

## Model ABI change in 0.2.1

Rebuild all consumers. Use `trm_param_path(i)` and `trm_param_type(i)` in C.
C++ `kParams[i]` returns a view by value and requires linking the C model.
With both APIs linked, measured model data fell by 30.21% on MIPS32 and ARMv7
and 50.25% on AArch64 and x86-64. These are ELF section sizes, not process RSS.
[Detailed report and migration guide](docs/model-memory.md) · [Raw CSV](docs/model-memory.csv)

## Runtime benchmark (Linux x86-64)

[Runtime report and raw data](docs/runtime/report.md) · [Benchmark source](bench/runtime)

With both APIs active, median process RSS fell by 580 KiB on both test hosts.
Random indexed reads used 46–48% less CPU time per parameter. Full scans
changed little on WSL2. C++ length reads regressed there. See the report
for paired measurements, limitations and reproduction steps.

## API reference

Run `doxygen Doxyfile` from the repository root and open
`docs/doxygen/html/index.html`. Alternatively download the `doxygen-html`
artifact from a successful [CI run](https://github.com/JORN-ST/libtrModern/actions/workflows/ci.yml),
extract it and open `index.html`.

## Related projects

- Server: https://github.com/JORN-ST/modern-acs
- Simulator: https://github.com/JORN-ST/ont-simulator

## modernTR

libtrModern, modern-acs and ont-simulator form one project: modernTR.

## Codec contract

Pass one complete envelope and keep its buffer alive while reading parameter
name views. The parser matches local names and checks paired tags. It does
not resolve namespace URIs or validate arbitrary XML. DTDs and CDATA are
unsupported. Limits are 32 nested elements, 64 parameter names and 63 bytes
of decoded ID. IDs support the five predefined XML entities. Parameter names
retain their original XML text. Discard output on error.

## Development

Use CMake, Ninja, GCC, Clang, Python 3 and Cargo. Override compiler paths with
GCC, GXX, CLANG and CLANGXX. The older model test downloads a Broadband Forum
fixture on first use. Run `bash scripts/ci.sh --generators-only` for generator checks.

See the [roadmap](ROADMAP.md) for milestones and acceptance criteria.

### Cross builds under QEMU

The cross jobs run independently in Debian Bookworm. For MIPS32 little-endian
install cmake, ninja-build, gcc-mipsel-linux-gnu, g++-mipsel-linux-gnu,
libc6-dev-mipsel-cross and qemu-user. From the repository root run
`bash scripts/cross-test.sh mipsel-linux-gnu`. Use a fresh build directory
when changing compilers. The script builds Debug libraries with SQLite,
prints the codec executable's ELF header and runs CTest via qemu-mipsel
with the target sysroot. CI archives static libraries and LastTest.log.
Other targets are arm-linux-gnueabihf and aarch64-linux-gnu.

## Model values and session

All TR-181 parameter instances live in one static RAM structure (`trm_model`); `trm_model_get`/`trm_model_set` validate access and types and return CWMP fault codes. The codec extracts parameter names and values and writes/parses Fault 9000-9019. `trm_session_t` is the CWMP session state machine with a fixed RPC queue and exponential-backoff retry.
