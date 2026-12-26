# libtrModern

![C](https://img.shields.io/badge/C-11-blue) ![C++](https://img.shields.io/badge/C%2B%2B-23-blue) ![CMake](https://img.shields.io/badge/CMake-Ninja-green) ![SQLite](https://img.shields.io/badge/SQLite-3.55-lightgrey) ![Rust](https://img.shields.io/badge/Rust-generator-orange) ![Python](https://img.shields.io/badge/Python-generator-yellow) ![License](https://img.shields.io/badge/License-PolyForm%20Noncommercial-red)


Modern TR-069/TR-181 library in C11 and C++23.

- Full TR-181 Device:2.14 model generated from Broadband Forum XML:
  3832 parameters, 471 objects, descriptors in RAM 293.6 KiB x86-64.
- Generators: Python reference and Rust production, golden test in CI.
- Codec v1: streaming SOAP/XML, zero allocation in C,
  span/string_view/expected in C++23.
- Backup: SQLite 3.55.0, schema v1. Version 0.2.0, codec 1.
- Tests: CTest + Unity, GCC/Clang 23/ASan+UBSan, scripts/ci.sh 8/8 PASS.
- Documentation: docs/PROJECT.md, Doxygen in docs/doxygen/html.

## Related projects

- Server: https://github.com/JORN-ST/modern-acs
- Simulator: https://github.com/JORN-ST/ont-simulator

## modernTR

libtrModern, modern-acs and ont-simulator form one project: modernTR.
