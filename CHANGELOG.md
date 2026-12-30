# Changelog

## [0.2.1](https://github.com/JORN-ST/libtrModern/compare/v0.2.0...v0.2.1) - 2026-12-27

### Added
- Exact binary lookup of borrowed TR-181 paths via C11 trm_param_find and C++23 trmodern::find_param (#9).
- C-only builds with TRM_CPP=OFF and separate c and cpp branch defaults (#10).
- [Android benchmark, plots and 1,440 samples](bench/mobile/README.md). On moto e15, parsing and resolving 256 names at 64 per RPC took 295.69 µs median versus 2458.62 µs for linear search (8.31×). No auxiliary index.
- GitHub Actions C and C++ performance checks with same-run linear baseline, median, P95 and raw artifacts (#11).
- Embedded build profiles, model subsets, stack checks and cross-architecture measurements.

### Changed
- Compact descriptors share a single path pool. **ABI change**: rebuild consumers and link C++ views to the C model. See [migration notes](docs/model-memory.md).
- SQLite backups use the compiled library version and active model count. Codec and backup schema remain at version 1 (#12).

## 0.2.0 - 2026-12-26
- Full TR-181 Device:2.14 model, 3832 parameters, 471 objects
- Python and Rust generators with golden test
- C11 and C++23 codec, SQLite backup, versioning
- Doxygen documentation, local CI 8/8

## Unreleased
- Model values in RAM: all parameter instances in one static structure, get/set API with type validation and CWMP fault codes 9005-9008 (C and C++ tests).
- Codec: Set/GetParameterValues name/value extraction, Fault 9000-9019 write/parse on the tokenising parser.
- CWMP session state machine with fixed RPC queue and exponential-backoff retry.
- Session benchmark now measures parse + session + model set + InformResponse.
