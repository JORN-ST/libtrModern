#!/usr/bin/env python3
"""Test: starszy model TR-181 2.13, generacja Python+Rust, zgodnosc i sanity."""
import subprocess, sys, urllib.request, pathlib, re
URL = "https://cwmp-data-models.broadband-forum.org/tr-181-2-13-0-common.xml"
xml = pathlib.Path("/tmp/tr-181-2-13-0-common.xml")
if not xml.exists():
    print(f"pobieram {URL}")
    urllib.request.urlretrieve(URL, xml)
print(f"XML: {xml.stat().st_size} B")
subprocess.run([sys.executable, "tools/gen_model.py", str(xml),
                "/tmp/old_py.h", "/tmp/old_py.c", "/tmp/old_py.hpp"], check=True)
subprocess.run(["./tools/gen-rs/target/release/gen-model", str(xml),
                "/tmp/old_rs.h", "/tmp/old_rs.c", "/tmp/old_rs.hpp"], check=True)
for ext in ("h", "c", "hpp"):
    py = [l for l in pathlib.Path(f"/tmp/old_py.{ext}").read_text().splitlines() if "model sha256" not in l]
    rs = [l for l in pathlib.Path(f"/tmp/old_rs.{ext}").read_text().splitlines() if "model sha256" not in l]
    assert py == rs, f"rozjazd generatorow .{ext}"
    print(f"golden .{ext} OK")
h = pathlib.Path("/tmp/old_py.h").read_text()
count = int(re.search(r"TRM_PARAM_COUNT (\d+)", h).group(1))
print(f"parametrow w starszym modelu: {count}")
assert 3000 < count < 3832, "starszy model powinien miec mniej parametrow niz 2.14 (3832)"
c = pathlib.Path("/tmp/old_py.c").read_text()
assert "Device.DeviceInfo.Manufacturer" in c
paths = re.findall(r'\{"([^"]+)"', c)
assert paths == sorted(paths), "sciezki nieposortowane"
assert len(paths) == count
print("test_old_model PASS")
