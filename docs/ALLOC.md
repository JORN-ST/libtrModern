# Optional allocation: architecture and trade-offs

## Goal

The default libtrModern core remains allocation-free, `no_std` and free of unsafe
library code. The optional additive Cargo feature `alloc` enables owned runtime
state without importing `std`, adding an external runtime crate, or changing the
generated model or borrowed SOAP parser. The dedicated `rust-alloc` branch is
based on the native `rust` branch; the latter remains unchanged.

| Layer | Allocation strategy |
|---|---|
| TR-181 paths and eight-byte descriptors | Immutable generated static data, shared by both modes |
| SOAP parser and InformResponse generator | Caller-owned buffers, fixed depth/ID/name limits, borrowed slices |
| Device values | Sparse sorted `Vec<(usize, String)>`, only populated values allocated |
| Pending RPCs | `VecDeque<Vec<u8>>`, owns validated complete messages |
| Outstanding RPC correlation | One owned ID (maximum codec MAX_ID bytes), explicit begin/complete/reset |

`ValueStore::set` checks descriptor access; `record` is the device-side path for
observations including read-only telemetry. Values are UTF-8 text, not full
TR-181 type validation or a persistent configuration database. The selected model
profile fixes the descriptor index namespace; instance expansion remains the
caller's job. A binary search takes O(log n); insertion/removal takes O(n) due to
shifting the compact vector. FIFO enqueue/pop is amortized O(1) apart from
validation and copying the SOAP payload. `Session` correlates one outstanding ID
and owns its queue; it deliberately does not implement the complete CWMP state
machine, transport, retry policy, authentication or ACS.

## Build and embed

```toml
[dependencies]
libtrmodern = { git = "https://github.com/JORN-ST/libtrModern", branch = "rust-alloc", default-features = false, features = ["alloc", "profile-gpon"] }
```

Omit `alloc` to compile the heapless API only. Profiles remain mutually exclusive.
A Linux binary using Rust std already has a global allocator. On bare metal, the
final executable must supply and initialize an appropriate global allocator and
OOM/panic policy; compiling an rlib is not proof of working firmware or a heap.
Static linkage and dynamic allocation are independent: a statically linked
executable can allocate heap memory. Cargo resolves features additively across
dependents, so inspect the final dependency graph with `cargo tree -e features`.

```rust
use libtrmodern::{model, runtime::{Limits, ValueStore, Session}};
let limits = Limits {
    max_entries: 64,
    max_item_bytes: 128,
    max_payload_bytes: 8192,
};
let mut values = ValueStore::new(limits);
let index = model::find(b"Device.DeviceInfo.Manufacturer").unwrap();
values.record(index, "Example ONT").unwrap();
assert_eq!(values.get(index), Some("Example ONT"));
let mut session = Session::new(limits);
session.begin(b"rpc-42").unwrap();
session.complete(b"rpc-42").unwrap();
```

## Explicit budgets and errors

A store/queue is initially empty and uses no heap until needed. Entry count,
per-item size and total retained payload are independent caller-supplied limits.
The queue checks size/count before parsing, and only accepts the bounded codec's
supported message subset. All allocation sites use fallible `try_reserve_exact`;
a failed allocation, invalid index, read-only remote write, malformed message or
limit violation returns a typed error and preserves previous logical state.
UTF-8 lengths are counted in bytes. Arithmetic is checked before addition.
`remove` and `pop` transfer ownership, decreasing the container's payload budget;
`clear`/session reset free owned entries and backing buffers. Capacity after
individual removal may remain reserved. No shared ownership cycles are used.

These are **logical limits, not whole-process hard heap quotas**. Allocator
metadata, alignment, capacity rounding, descriptor storage, call stack, transient
replacement copies, caller-owned returned values and the session's separate
ID (up to 63 bytes) are outside the payload budget.
`ValueStore::reserved_capacity_bytes()` reports requested vector/string capacity
bytes excluding inline struct and allocator overhead, not RSS. Replacing an existing
value reuses its retained string capacity. Only growth beyond capacity calls
fallible reserve, before clearing the old contents; failure leaves the prior
value intact. Shrinking a value does not shrink its allocation. Over a long
workload, reserved capacities can accumulate to approximately max_entries ×
max_item_bytes (plus capacity rounding and table storage), even if the current
payload budget is much smaller. Remove transfers the String (including its
capacity) to the caller, which should drop it when finished; clear frees the
container. Growth may transiently require both old and new storage inside the
allocator. None of these APIs promise zeroization of previously stored bytes. Ownership/RAII prevents common dangling pointers and double
frees in safe code; it does not prove absence of leaks (forget/cycles in consumer
code), fragmentation, allocation latency spikes or process-level OOM. The
allocator can still abort instead of returning null. For hard real-time
requirements, prefer the existing fixed-buffer API or a caller-provided arena
with a measured and enforced total allocation budget.

## Validation

Tests cover both build modes for five profiles; unchanged model hashes and
borrowed codec parity; limits at zero and exact boundary; UTF-8 accounting;
access control, FIFO and ownership; session ID correlation; repeated
fill/update/drain; arithmetic overflow; and actual allocation-failure injection.
The test-only global allocator returns null at selected allocation and growth
sites and verifies that failed operations leave prior state intact. The small
unsafe adapter is restricted to that integration-test executable and is not
linked into the library. Native and ARM64 QEMU execute tests; Cortex-M4 is
compile-only with and without alloc. No physical GPON performance is asserted.

## Benchmark and visualization

Run the benchmark from the repository root:

```bash
cargo run --locked --release --example alloc_compare --features alloc > comparison.csv
python3 scripts/plot-alloc.py comparison.csv comparison.svg --subtitle "Your CPU / Rust version"
```

The example compares a synthetic sorted inline store (64 slots of 128 bytes,
index and length metadata) and the actual feature-gated sparse vector with the
same maximum entries, item size and total payload. Tests use 0/1/8/16/32/64
resident values at 16/128 bytes. Capacity is measured after filling. Timing
uses 7 alternating-order repetitions of 100,000 update/get pairs with warm-up,
black-boxed inputs and returned-value checks; median ns/pair. This is a comparable
storage microbenchmark, not a feature-equivalent prior production library, not
SOAP throughput, and not a test of heap fragmentation. At full occupancy and
maximal values, metadata overhead may make dynamic allocation larger; update
allocations can be slower even when sparse memory savings are large.

See [benchmark results](benchmarks/README.md).

For the capacity-reuse optimization and same-host before/after timing, see [issue #21 benchmark](benchmarks/OPTIMIZATION.md).
