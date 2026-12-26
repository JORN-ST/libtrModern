"""Produce a Markdown table from one or more run.py CSV files."""
import csv
from pathlib import Path
from statistics import median, quantiles
import sys

apis = ["C", "CPP", "BOTH"]
tests = ["access", "random", "length", "scan"]
checks = {}
for path in sys.argv[1:]:
    print("## " + Path(path).stem + "\n")
    with open(path) as f:
        rows = list(csv.DictReader(f))
    data = {(r["api"], r["test"], r["variant"], int(r["round"])): r for r in rows}
    if len(data) != len(rows) or len(data) != 21 * 3 * 2 * 4:
        raise ValueError("Incomplete or duplicate samples")

    def values(api, test, variant, field):
        samples = []
        for i in range(1, 22):
            r = data[api, test, variant, i]
            key = (api == "BOTH", test)
            match = (r["checksum"], r["operations"])
            if checks.setdefault(key, match) != match:
                raise ValueError("Mismatched workload")
            x = int(r[field])
            samples.append(x / int(r["operations"]) if field.endswith("_ns") else x)
        return samples

    print("| API | RSS KiB | PSS KiB | Private Dirty KiB | Anonymous KiB |")
    print("|---|---:|---:|---:|---:|")
    for api in apis:
        cells = []
        for metric in ("rss_kib", "pss_kib", "dirty_kib", "anon_kib"):
            a, b = [median(values(api, "access", v, metric)) for v in ("old", "new")]
            cells.append(f"{a} → {b} ({b-a:+})")
        print("|", api, "|", " | ".join(cells), "|")
    print("\n| API | Test | CPU ns przed | CPU ns po | Zmiana CPU | Q1 … Q3 | Szybsze pary | Czas rzeczywisty ns przed → po |")
    print("|---|---|---:|---:|---:|---:|---:|---:|")
    for api in apis:
        for test in tests:
            a, b = [values(api, test, v, "cpu_ns") for v in ("old", "new")]
            wall = [median(values(api, test, v, "wall_ns")) for v in ("old", "new")]
            changes = [100 * (y/x - 1) for x, y in zip(a, b)]
            q1, mid, q3 = quantiles(changes, method="inclusive")
            print(f"| {api} | {test} | {median(a):.3f} | {median(b):.3f} | {mid:+.1f}% | "
                  f"{q1:+.1f}% … {q3:+.1f}% | {sum(x < 0 for x in changes)}/21 | "
                  f"{wall[0]:.3f} → {wall[1]:.3f} |")
    print()
