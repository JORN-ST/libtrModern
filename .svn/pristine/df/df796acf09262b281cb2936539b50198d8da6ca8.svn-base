# libtrModern + modern-acs

Modern TR-069/TR-181 stack: one data model, C and C++23 library,
Go ACS server, ONT simulator, TimescaleDB telemetry.

## Repositories (Subversion on vUbu)

| Repository | Working copy | Revision | Contents |
|---|---|---|---|
| libtrModern | ~/libcwmp | r15 | C11 + C++23 library, model generator Python/Rust, codec, SQLite backup |
| modern-acs | ~/modern-acs | r17 | Go ACS server, panel, profiles, telemetry, ONT simulator |

## libtrModern 0.2.0

- Full TR-181 Device:2.14 model generated from Broadband Forum XML:
  3832 parameters, 471 objects, descriptors in RAM 293.6 KiB x86-64.
- Generators: Python reference and Rust production, golden test in CI,
  byte-identical output, old model 2.13 test (3697 parameters).
- Codec v1: streaming SOAP/XML parse, zero allocation in C,
  span/string_view/expected in C++23, same test vectors.
- Backup: SQLite 3.55.0 amalgamation, schema v1, model snapshot.
- Versioning: library 0.2.0, codec 1, backup schema 1, model Device:2.14.
- Tests: CTest + Unity, GCC/Clang 23/ASan+UBSan, local CI scripts/ci.sh, 8/8 PASS.
- Live log: ~/libcwmp/live.log, watch with tail -f.

## modern-acs

- Go 1.27 server, cgo to libtrModern, panel http://100.94.125.103:8080/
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

- Model values in RAM with get/set API and type validation.
- Real XML tokenizer, session state machine, HTTP transport in library.
- ARM/MIPS cross-compile and QEMU tests.
- TLS mutual, delta firmware update, USP/MQTT bridge.
- Prototype device on RTL960 boards, full model demo.
