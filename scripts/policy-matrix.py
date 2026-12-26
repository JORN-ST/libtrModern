"""Measure eight production variants for one Linux target from the repository root."""
import csv
import os
from pathlib import Path
import statistics
import subprocess as sp
import sys
import tempfile

target = sys.argv[1]
if target not in ("native", "mipsel-linux-gnu", "arm-linux-gnueabihf", "aarch64-linux-gnu"):
    raise SystemExit("unknown target")
prefix = "" if target == "native" else target + "-"
out = Path(sys.argv[2])
out.mkdir(parents=True, exist_ok=True)
options = ["-DTRMODERN_WITH_SQLITE=OFF", "-DTRM_MEASURE=ON", "-DBUILD_SHARED_LIBS=OFF",
           "-DCMAKE_C_COMPILER=" + prefix + "gcc", "-DCMAKE_CXX_COMPILER=" + prefix + "g++"]
if prefix:
    arch = target.split("-")[0]
    options.extend(["-DCMAKE_TOOLCHAIN_FILE=cmake/LinuxCross.cmake", "-DTRM_TRIPLE=" + target,
                    f"-DCMAKE_CROSSCOMPILING_EMULATOR=qemu-{arch};-L;/usr/{target}"])
else:
    # Pin only benchmark children, never the build.
    core = max(os.sched_getaffinity(0))


def output(*args):
    return sp.check_output(args, text=True)


def runtime(exe, raw):
    if prefix:
        return [""] * 7
    samples = []
    for i in range(10):
        load = int(output("taskset", "-c", str(core), exe.parent / "bench_load",
                          exe.parent / "libtrmodern_measure.so"))
        with sp.Popen(["taskset", "-c", str(core), exe, "--wait"], text=True,
                      stdin=sp.PIPE, stdout=sp.PIPE) as p:
            try:
                first, lookup, parse, checksum = p.stdout.readline().strip().split(",")
                mem = {}
                for line in Path(f"/proc/{p.pid}/smaps_rollup").read_text().splitlines()[1:]:
                    k, v, *_ = line.split()
                    mem[k[:-1]] = int(v)
            finally:
                if p.poll() is None:
                    p.communicate("x")
            if p.returncode or not int(checksum):
                raise RuntimeError("benchmark failed")
            row = [load, int(first), float(lookup), float(parse), mem["Rss"], mem["Pss"], mem["Private_Dirty"]]
            if i:
                raw.writerow([profile, ipo, i, *row, checksum])
                samples.append(row)
    return list(map(statistics.median, zip(*samples)))


def inspect(build, raw):
    exe = build / "bench_policy"
    read = prefix + "readelf"
    headers = output(read, "-W", "-l", exe)
    dynamic = output(read, "-W", "-d", exe)
    stack = next(x for x in headers.splitlines() if "GNU_STACK" in x)
    if ("GNU_RELRO" not in headers or "NOW" not in dynamic or "RWE" in stack
            or "DYN" not in output(read, "-h", exe) or "Build ID" not in output(read, "-n", exe)):
        raise RuntimeError("incomplete ELF hardening")
    sections = {}
    for line in output(prefix + "size", "-A", exe).splitlines():
        if line.startswith("."):
            name, size, *_ = line.split()
            sections[name] = int(size)
    stripped = build / "stripped"
    sp.check_call([prefix + "strip", "-o", stripped, exe])
    sizes = [(build / name).stat().st_size for name in
             ("libtrmodern.a", "libtrmodern_measure.so", "stripped")]
    frames = []
    with (out / f"{profile}-{ipo}.su").open("w") as report:
        for path in build.rglob("*.su"):
            for line in path.read_text().splitlines():
                if "codec.c:" in line and "trm_" in line:
                    print(line.split("/src/")[-1], file=report)
                    frames.append(int(line.split("\t")[1]))
    if not frames:
        raise RuntimeError("missing GCC frame data")
    with exe.open("rb") as f:
        os.fsync(f.fileno())
    return [*sizes, *(sections.get(k, 0) for k in (".text", ".rodata", ".data", ".bss")),
            sum(v for k, v in sections.items() if k.startswith((".rel.", ".rela.", ".relr."))),
            max(frames), *runtime(exe, raw)]


(out / "compiler.txt").write_text(output(prefix + "gcc", "--version") + output(prefix + "gcc", "-dumpmachine"))
with (out / "matrix.csv").open("w") as f, (out / "samples.csv").open("w") as r:
    writer, raw = csv.writer(f, lineterminator="\n"), csv.writer(r, lineterminator="\n")
    metrics = "dlopen_ns first_scan_ns lookup_ns soap_ns rss_kib pss_kib dirty_kib".split()
    raw.writerow(["profile", "ipo", "sample", *metrics, "checksum"])
    writer.writerow("target profile ipo archive_B shared_B stripped_B text_B rodata_B data_B bss_B reloc_B max_frame_B".split() + metrics)
    for profile in ("Release", "Performance", "EmbeddedSize", "EmbeddedMinimal"):
        for ipo in ("OFF", "ON"):
            with tempfile.TemporaryDirectory(dir=os.getenv("BENCH_DIR", Path.home())) as tmp:
                b = Path(tmp)
                sp.check_call(["cmake", "-S", ".", "-B", b, "-G", "Ninja", *options,
                               "-DTRM_PROFILE=" + profile, "-DTRM_IPO=" + ipo])
                sp.check_call(["cmake", "--build", b, "-j2", "--target", "trmodern_measure",
                               "bench_load", "bench_policy", "test_model", "test_codec"])
                sp.check_call(["ctest", "--test-dir", b, "-R", "^(codec|model|policy)$",
                               "--no-tests=error", "--output-on-failure"])
                writer.writerow([target, profile, ipo, *inspect(b, raw)])
                f.flush()
