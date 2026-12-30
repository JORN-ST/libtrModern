# libtrModern Model Generator Contract

- Input: `model/tr-181-2-14-1-common.xml`
- Outputs: `include/libtrModern/model_generated.h`, `src/model_generated.c` and `include/libtrModern/model_generated.hpp`
- Determinism: sort by parameter path; do not include timestamps.
- The generated code header records the model hash.
- Python is the reference implementation; Rust is the production generator.
- Golden test: both generators must produce identical output and SHA-256 hashes. Any difference fails CI.
- Parameter type in contract v1: `string` for every parameter. Specific types belong to a future contract version.

## Rekord kompaktowy

The `tools/templates` files define a shared format. Python and Rust independently calculate offsets, lengths and access permissions. The Rust generator requires `sha256sum`.

Allowed path characters are ASCII letters, digits, periods, underscores, hyphens, spaces and braces. Trailing spaces present in version 2.13 are preserved. Each string may contain at most 65,535 bytes excluding NUL; the pool may contain at most 4,294,967,295 bytes. An empty model is an error.

```sh
python3 tools/gen_model.py model/tr-181-2-14-1-common.xml \
  include/libtrModern/model_generated.h src/model_generated.c \
  include/libtrModern/model_generated.hpp
bash scripts/ci.sh --generators-only
```

[Record layout, measurements and migration](model-memory.md)
