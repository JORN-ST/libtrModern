# Native Rust architecture

## Compact model and generator

The checked-in canonical XML `model/tr-181-2-14-1-common.xml` is the source of truth. Cargo's build.rs uses the same documented, restricted object/parameter extraction as the existing Rust generator on branch c: ignore template models beginning with _, combine object and parameter names, preserve access flags and significant spaces, deduplicate deterministically by first occurrence, sort bytewise and filter profiles from tools/model-profiles.txt.

Generated artifacts go to Cargo OUT_DIR, never into version-controlled source. Each descriptor is repr(C), eight bytes: 32-bit path offset, 16-bit byte length, 8-bit access, 8-bit type ID. One immutable NUL-terminated byte pool stores each path once. There is no auxiliary index. Exact binary lookup is O(log N); no heap allocation or C pointers are needed. All descriptor offsets, separators, lengths and profile hashes are tested. The type label follows the current C model contract (string); it is not an authoritative type declaration for every TR-181 property.

## CWMP codec

A bounded local-name SOAP parser and escaped InformResponse generator. The parser uses byte slices, an explicit fixed-depth stack (32), a 64-byte ID buffer (63 bytes plus terminator) and at most 64 borrowed parameter-name slices. It handles qualified closing-tag matching, comments, processing instructions, scoped RPC selection and the five predefined XML entities in IDs. Input and output use caller-owned buffers; no allocations, exceptions, recursion, unsafe Rust or FFI.

The runtime adds one intentional stricter rule versus the C snapshot: XML-illegal ASCII controls below 0x20, except TAB/LF/CR, are rejected anywhere in the input, including comments and IDs. See issue #14 and differential fixture. The writer validates ID limits and escapes output, requiring space for the terminating NUL.

## Optional runtime allocation

The additive, opt-in `alloc` feature adds bounded owned data values, RPC FIFO
and correlation state. Value updates reuse retained capacity and reserve growth fallibly before modifying old contents. The same compact static model and caller-buffer codec
are shared with the heapless baseline. See [design, budget semantics, API and
trade-offs](ALLOC.md).

## Portability boundaries

The library is no_std, runtime dependency-free, and statically links through Cargo. SHA-256 is only a build-host and test dependency. The ARM64 Linux musl test harness links std and runs in QEMU; the Cortex-M4 build only compiles the minimal model and codec. No namespace URI validation, general XML/DTD parser, complete CWMP session, SQLite backup, protocol conformance or real ONT hardware support is implied.
