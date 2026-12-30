# libtrModern roadmap

These are proposed milestones. A version is ready when its acceptance checks pass.
The current 0.2.x baseline provides generated TR-181 descriptors, a bounded SOAP
codec and SQLite backup. It does not implement a complete CWMP session.

## 0.3 — SOAP and CWMP interoperability

- [x] Share one offset-based table across C and C++. See the [measurements](docs/model-memory.md).

- [x] Share parsing across C and C++, preserve ID with mustUnderstand, escape XML
  text and select the RPC directly inside Body. See [#3](https://github.com/JORN-ST/libtrModern/issues/3).
- [ ] Resolve namespace URIs, handle numeric character references and report
  distinct errors for malformed XML, unsupported RPCs and capacity limits.
- [ ] Test equivalent prefixes, wrong namespace URIs, SOAP Fault and captured
  requests from two independent peers. Track peak stack and heap on ARM.

## 0.4 — Model values and session state

Implement typed RAM get/set, access flags, Inform, GetParameterValues and
SetParameterValues. Replay a session and check IDs, retry transitions, CWMP
fault codes and rollback on a partially invalid write.

## 0.5 — Transport

Add HTTP(S) with timeouts, certificate validation and optional mutual TLS.
Test reconnect, expired certificates and rejected credentials against a test ACS.

## 0.6 — Persistent instances

Implement AddObject, DeleteObject and transactional SQLite persistence.
Verify stable instance numbers after reboot and recovery after interrupted writes.

## 0.7 — End-to-end modernTR

Run modern-acs and ont-simulator together in CI. Verify provisioning, readback,
a rejected write and reconnect using reproducible fixtures.

## 0.8 — Embedded targets

- [x] Add Linux profiles, model subsets, stack checks and an eight-variant optimization matrix per target.

Maintain full CTest builds on ARMv7, AArch64 and little-endian MIPS under QEMU.
Provide OpenWrt packaging and an RTL960 prototype demo. Publish flash, RAM,
stack and latency measurements for the full model.

## 0.9 — Qualification

Publish an interoperability matrix, fuzz regression corpus and soak-test results.
Define memory and latency budgets from the 0.8 measurements and enforce them in CI.

## 1.0 — Stable library

Freeze the C ABI, document ownership and supported CWMP/TR-181 profiles,
and test upgrades from 0.9 including backup migration. Ship a reproducible
release with a sample client and a list of known limitations.

## Later exploration

Evaluate delta firmware updates and a USP/MQTT bridge independently of 1.0.

## Done
- [x] Model values in RAM with get/set API
- [x] Fault handling and parameter values in codec
- [x] Session state machine, RPC queue, retry/backoff
