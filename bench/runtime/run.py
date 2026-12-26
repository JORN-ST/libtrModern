"""Run from repository root on Linux. No root privileges required."""
import csv
import os
from pathlib import Path
import platform
import subprocess as sp
import sys
import tempfile

BASE = "31a59e07217eb6ab4f34db38f69f5915eb63bc09"
NEW = "6e5e95ae7135fcac073284a4aed6fd6259ae1c59"
N = 21
API = ["C", "CPP", "BOTH"]
TESTS = ["access", "random", "length", "scan"]
FLAGS = ["-O3", "-fPIE", "-fno-lto", "-Wall", "-Wextra", "-Werror"]
src = Path("bench/runtime")


def build(tmp, tag, rev):
    root = tmp / tag
    root.mkdir()
    for name in ("include/libtrModern/model_generated.h", "include/libtrModern/model_generated.hpp",
                 "src/model_generated.c"):
        path = root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(sp.check_output(["git", "show", rev + ":" + name]))
    flags = FLAGS + ["-I" + str(root / "include"), "-c"]
    c = ["gcc", "-std=c11", *flags]
    sp.check_call(c + [root / "src/model_generated.c", "-o", root / "data.o"])
    sp.check_call(c + [src / "access.c", "-o", root / "c.o"])
    sp.check_call(["g++", "-std=c++23", *flags, "-x", "c++", src / "access.c", "-o", root / "cpp.o"])
    for api in API:
        parts, defines = [], []
        if api != "CPP":
            parts.append(root / "c.o")
            defines.append("-DWITH_C")
        if api != "C":
            parts.append(root / "cpp.o")
            defines.append("-DWITH_CPP")
        if tag == "new" or api != "CPP":
            parts.append(root / "data.o")
        sp.check_call(c + defines + [src / "main.c", "-o", root / "main.o"])
        sp.check_call(["g++", "-pie", "-Wl,-z,now", root / "main.o", *parts, "-o", root / api])


        with (root / api).open("rb") as binary:
            os.fsync(binary.fileno())
        relocs = sp.check_output(["readelf", "-rW", root / api], text=True)
        print(tag, api, "RELATIVE", relocs.count("_RELATIVE "), file=sys.stderr)


def measure(binary):
    with sp.Popen([binary], stdin=sp.PIPE, stdout=sp.PIPE, text=True) as p:
        try:
            rows = [list(map(int, p.stdout.readline().split())) for _ in TESTS]
            if any(len(row) != 5 for row in rows):
                raise RuntimeError(f"invalid benchmark output from {binary}")
            mem = {}
            for line in Path(f"/proc/{p.pid}/smaps_rollup").read_text().splitlines()[1:]:
                key, value, *_ = line.split()
                mem[key.rstrip(":")] = int(value)
        finally:
            p.stdin.write("x")
            p.stdin.close()
        if p.wait() != 0:
            raise RuntimeError(binary)
        return rows, [mem[k] for k in ("Rss", "Pss", "Private_Dirty", "Anonymous")]


def main():
    core = max(os.sched_getaffinity(0))
    model = next(s.split(":", 1)[1].strip() for s in Path("/proc/cpuinfo").read_text().splitlines()
                 if s.startswith(("model name", "Hardware")))
    print(model, platform.release(), "CPU", core, sp.getoutput("gcc -dumpfullversion"), file=sys.stderr)
    writer = csv.writer(sys.stdout, lineterminator="\n")
    writer.writerow("round api variant rss_kib pss_kib dirty_kib anon_kib test operations cpu_ns wall_ns checksum".split())
    checks = {}
    with tempfile.TemporaryDirectory(dir=os.getenv("BENCH_DIR", Path.home())) as work:
        tmp = Path(work)
        build(tmp, "old", BASE)
        build(tmp, "new", NEW)
        os.sched_setaffinity(0, {core})
        for i in range(N + 1):
            for j in range(len(API)):
                api = API[(i + j) % len(API)]
                for tag in (("old", "new") if i % 2 else ("new", "old")):
                    rows, mem = measure(tmp / tag / api)
                    for test, ops, cpu, wall, check in rows:
                        key = (api == "BOTH", test)
                        if not check or checks.setdefault(key, check) != check:
                            raise ValueError(f"checksum mismatch {api} {tag} {test}")
                        if i:
                            writer.writerow([i, api, tag, *mem, TESTS[test], ops, cpu, wall, check])


if __name__ == "__main__":
    main()
