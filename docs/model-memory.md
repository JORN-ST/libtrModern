# TR-181: Shared C and C++ Model and Memory Measurements

[RSS, PSS and CPU-time report on two hosts](runtime/report.md)

## What changes on an ONT

For 3,832 Device:2.14 parameters, both language interfaces now read one
record table and one path pool. In the MIPS32r2 measurement, an image using
both APIs contains 212,483 B of model data instead of 304,448 B, a reduction
of 91,965 B. If firmware uses only C, the appropriate baseline is 227,808 B
and the reduction is 15,325 B. Choose the row based on which tables are
actually linked into the program.

The model contains metadata only. It excludes parameter values, message
buffers, object instances and the SQLite database. One library copy serves
many sessions; savings do not automatically multiply by the number of ONTs
or sessions.

## Why the previous representation was larger

Each C record stored two addresses and an enum. Each of the two C++
`std::string_view` values stored an address and a length. On a 64-bit ABI,
the enum also required 4 bytes of padding. The linker already merged
identical string literals. The cost of using both APIs came from keeping
two different tables even though their paths were shared.

| ABI | Previous C | Previous C++ | Both tables | New table |
|---|---:|---:|---:|---:|
| 32-bit | 12 × 3832 = 45,984 B | 20 × 3832 = 76,640 B | 122,624 B | 30,656 B |
| 64-bit | 24 × 3832 = 91,968 B | 40 × 3832 = 153,280 B | 245,248 B | 30,656 B |

Each record now occupies 8 B. The table-only reduction is 33.33% for C on
32-bit and 66.67% on 64-bit; for C++ it is 60% and 80%, respectively. The
whole model saves less because path strings still occupy 181,817 B.

## Reading a record

| Bytes | Field | Meaning |
|---|---|---|
| 0–3 | path_offset | Byte offset from the beginning of `trm_path_pool` |
| 4–5 | path_length | Text length in bytes, excluding the terminating NUL |
| 6 | access | 0 means read-only; 1 means read and write |
| 7 | type_id | 1 is the existing `string` label |

The first string, `Device.ATM.Link.{i}.AAL`, is 23 bytes long. Its NUL
occupies byte 23, and `Device.ATM.Link.{i}.Alias` begins at byte 24. If the
pool begins at address `0x80000000`, the second string is at
`0x80000018`. Moving the pool changes only its base address. A 16-bit offset
would cover only 65,536 positions, so offsets are 32-bit. A length describes
one name and fits in 16 bits.

The generators sort paths and advance the current offset by the string
length plus one. The compiler appends the final NUL. Generation fails on
overflow or disallowed characters. The existing simplification to the
`string` type remains. Adding types requires extending the name and length
mapping. The layout is native to the target ABI. Storing the raw structure
as a portable file would require defining byte order, versioning and range
validation.

## Linked-image results

All values except the final column are in bytes. Percentage saved is
`100 × (before − after) / before`. 1 KiB = 1024 B.

| Platform | API | Before | After | Saved | Reduction |
|---|---|---:|---:|---:|---:|
| MIPS32r2 LE | C | 227808 | 212483 | 15325 | 6.73% |
| MIPS32r2 LE | C++ | 258464 | 212483 | 45981 | 17.79% |
| MIPS32r2 LE | C and C++ | 304448 | 212483 | 91965 | 30.21% |
| ARMv7 HF | C | 227808 | 212483 | 15325 | 6.73% |
| ARMv7 HF | C++ | 258464 | 212483 | 45981 | 17.79% |
| ARMv7 HF | C and C++ | 304448 | 212483 | 91965 | 30.21% |
| AArch64 | C | 273792 | 212483 | 61309 | 22.39% |
| AArch64 | C++ | 335104 | 212483 | 122621 | 36.59% |
| AArch64 | C and C++ | 427072 | 212483 | 214589 | 50.25% |
| x86-64 | C | 273792 | 212487 | 61305 | 22.39% |
| x86-64 | C++ | 335104 | 212487 | 122617 | 36.59% |
| x86-64 | C and C++ | 427072 | 212487 | 214585 | 50.25% |

## Method and measurement limits

The baseline is commit
`31a59e07217eb6ab4f34db38f69f5915eb63bc09`. Measurements ran on Linux host B
(WSL2, x86-64), compiling the same model with Zig 0.14.1 as the Clang
driver, C11 and C++23, `-O2 -g0 -fPIC`, and LLD 23.1.8 with
`-shared --no-undefined`. Each variant has small functions that reference
the data. The previous C++ implementation used a table in the header; the
new implementation links to the C object. We measured 24 ELF images
without running them on physical boards.

We sum the `.rodata` and `.data.rel.ro` section sizes reported by GNU size.
In the previous model, string literals occupy 181,824 B, including the
7-byte `string` label and its NUL. Pointer-based records go into sections
that require relocations. In the new image, both data tables fit in
`.rodata`. The sum `181817 + 30656 + 7` is 212,480 B. The remainder is
3 B or 7 B of alignment. The measurement excludes code, GOT, relocation
tables, ELF headers and page alignment. Different flags, linkers or other
objects may change the result.

Read-only data may be shared between processes or remain in Flash if the
platform and linker script allow it. Not every page must be resident. To
evaluate process RAM, measure RSS, PSS and Private_Dirty separately under
the same workload. This report does not demonstrate a speedup. Access
requires adding the base address, but the smaller table may reduce cache
line reads. We do not force packing, avoiding unaligned reads on MIPS and
ARM.

## Reproducing the measurement

You need the local baseline commit, Bash, Git, tar, Zig, ld.lld, GNU size
and awk in `PATH`. From the repository root, run:

```sh
bash scripts/measure-model.sh > /tmp/model-memory.csv
diff -u docs/model-memory.csv /tmp/model-memory.csv
```

[Raw CSV results](model-memory.csv) contain both sections separately.
Different tool versions may change alignment.

## Client migration

This change breaks the ABI. Rebuild the library and every dependent
project. The new `trm_compact_params` symbol prevents an old reference to
`trm_params` from binding to a record with a different layout. The C header
retains `trm_params` as an alias. Replace reads of the `path` and `type`
fields with functions:

```c
const char *name = trm_param_path(i);
const char *type = trm_param_type(i);
if (name && type) {
    size_t bytes = trm_params[i].path_length;
    /* name[bytes] == 0 */
    (void)bytes;
}
```

Pointers remain valid until the library is unloaded; do not free them.
Both functions return NULL for an out-of-range index. C++ retains `size()`,
indexing and range-based iteration. Check the index before using `operator[]`.
The `ParamDesc` view is returned by value and refers to the same strings as
C. There is no `std::array` available through `data()` and record contents
are not constant expressions. C++ clients must link `trmodern` or
`trmodern_cpp`. SQLite retains paths, permissions and type names, so the
copy schema does not need migration.

## Correctness checks

Tests check bounds, pool continuity, NUL termination, sorting and shared
C/C++ addresses. An independent test compares records with the XML.
The Python and Rust generators must produce identical files. On Linux host B, all
3,832 SQLite rows after the change were also compared with the previous C
records. Paths, permissions and type labels were identical.
