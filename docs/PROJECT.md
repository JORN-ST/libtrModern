# libtrModern 0.2.1

libtrModern provides TR-181 Device:2.14 descriptors, a CWMP envelope codec
and SQLite snapshots (schema 1, SQLite 3.55.0). The generated model contains
3832 parameters and 471 objects. The Python and Rust generators are compared
in CI, including the SHA-256 digest.

## Shared offset model

[Runtime measurements](runtime/report.md) cover native Linux and WSL2.

See [the memory report and migration guide](model-memory.md) for measured
ELF section sizes on MIPS32, ARMv7, AArch64 and x86-64. The shared table
uses eight bytes per descriptor. Rebuild consumers after this ABI change.

## Build and test

See [Embedded Linux build profiles](embedded.md) for SDK integration, stack budgets, model subsets and the optimization matrix.

Run from the repository root with CMake 3.20+, Ninja and compilers supporting
C11 and C++23 (including std::expected).

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

Link C clients to `trmodern`, SQLite clients to `trmodern_backup` and C++23
clients to `trmodern_cpp`. Keep SQLite enabled for the full test suite.

## CWMP codec v1

Pass one complete envelope to trm_codec_parse() or trmodern::parse().
The parser dispatches on the direct child of Body. It compares local names
without resolving namespace URIs. It does not validate general XML or implement
a CWMP session. DTDs and CDATA are unsupported.

The C implementation uses no heap allocation. Keep the input alive and
unchanged while using parameter names. The ID is copied. Limits are 32 nested
elements, 64 parameter names and 63 decoded ID bytes. Only the five predefined
XML entities are decoded in IDs. Parameter names retain raw XML text.

```c
#include "libtrModern/codec.h"
#include <string.h>

int check_id(void) {
  char xml[1024];
  trm_message_t msg;
  int n = trm_codec_write_inform_response(xml, sizeof xml, "A&B");
  if (n < 0 || trm_codec_parse(xml, (size_t)n, &msg) != 0) return 1;
  return msg.rpc != TRM_RPC_INFORM_RESPONSE || strcmp(msg.id, "A&B") != 0;
}
```

## QEMU cross builds

CI uses Debian Bookworm with cmake, ninja-build and qemu-user. Install
`gcc-<target>`, `g++-<target>` and the matching libc development package.
Run one command per target, for example
`bash scripts/cross-test.sh mipsel-linux-gnu`.

| Target | Emulator | Development package |
|---|---|---|
| mipsel-linux-gnu | qemu-mipsel | libc6-dev-mipsel-cross |
| arm-linux-gnueabihf | qemu-arm | libc6-dev-armhf-cross |
| aarch64-linux-gnu | qemu-aarch64 | libc6-dev-arm64-cross |

CMake passes the target sysroot to QEMU via `-L`. Each job builds Debug
archives with SQLite and runs smoke, version, model, codec, codec_cpp,
backup, version2 and model_cpp. Download `libtrModern-<target>-debug`
from Actions for the static libraries and CTest LastTest.log.

[CI run 51987101587](https://github.com/JORN-ST/libtrModern/actions/runs/51987101587)
passed 8/8 tests per target on commit 76a5fb8. The MIPS binaries used
ELF32 little-endian, MIPS32r2 and ABI o32. User-mode emulation covers
functional behavior. Measure timing and memory separately on hardware.

## Related projects

[modern-acs](https://github.com/JORN-ST/modern-acs) and
[ont-simulator](https://github.com/JORN-ST/ont-simulator) are separate projects.
The following integration notes describe an earlier deployment. The library
test suite does not verify its server configuration or performance.

## modern-acs

- Go 1.27 server, cgo to libtrModern, panel on port 8080
  via Tailscale, responsive mobile UI in English.
- Menu: Dashboard, Devices, Model, Status, Backup, Live telemetry.
- CWMP endpoint /cwmp: Inform registration, InformResponse.
- API: /api/status (devices, uptime, ok/errors), /api/devices,
  /api/model, /api/profiles, /api/telemetry, /api/backup, /api/restore.
- Profiles: per device group by OUI, default fallback, settings in DB,
  sensitive values AES-256-GCM encrypted (MODERN_ACS_KEY).
- Database: TimescaleDB 2.32.3 / PostgreSQL 17 in Docker
  (container modern-acs-timescaledb, port 5432, volume timescale-data),
  telemetry hypertable: laser RSSI/Tx, temperature, uptime, FEC.
- ONT simulator tools/ont-sim: random TR-069 serials OUI-ONT-SERIAL,
  registration, full model exchange, telemetry.
  Measured: 1000 ONT, 100 concurrency, 1000/1000 OK, 200 devices/s,
  server RSS 13.2 MB idle, 22.2 MB after 1000 ONT.
- Tests: go vet, go test 8/8, CI scripts/ci.sh with HTTP smoke test.

## Security

- AES-256-GCM for sensitive profile parameters, HTTP security headers,
  no SQLite library rebuild, mutual TLS planned.

## Next steps

See the [roadmap](https://github.com/JORN-ST/libtrModern/blob/main/ROADMAP.md)
for namespace handling, session state, transport and hardware qualification.

## Model values, codec values, session

Static all-instances model values with validated get/set, parameter name/value extraction and Fault support in the codec, and a session state machine with RPC queue and backoff retry. See README and CHANGELOG.
