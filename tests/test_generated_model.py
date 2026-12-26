"""Compare emitted pool and rows against the source XML independently of templates."""
from pathlib import Path
import re
import xml.etree.ElementTree as ET

root = ET.parse("model/tr-181-2-14-1-common.xml")
expected = {}
for model in root.iter("model"):
    if model.get("name", "").startswith("_"):
        continue
    for obj in model.findall("object"):
        prefix = obj.get("base") or obj.get("name", "")
        for param in obj.findall("parameter"):
            suffix = param.get("base") or param.get("name")
            if suffix:
                access = param.get("access") or obj.get("access", "readOnly")
                expected.setdefault(prefix + suffix, "TRM_RW" if access == "readWrite" else "TRM_RO")

source = Path("src/model_generated.c").read_text()
pool = re.findall(r'^    "([^"\\]+)(?:\\0)?"', source, re.M)
rows = re.findall(r'\{(\d+), (\d+), (TRM_R[OW]), TRM_TYPE_STRING\}', source)
assert len(rows) == len(pool) == len(expected) == 3832
offset = 0
for name, (start, length, access), path in zip(pool, rows, sorted(expected)):
    assert name == path and access == expected[path], path
    assert int(start) == offset and int(length) == len(path.encode()), path
    offset += int(length) + 1
assert f"#define TRM_POOL_BYTES {offset}\n" in Path("include/libtrModern/model_generated.h").read_text()
print(f"Verified {len(rows)} descriptors against XML, {offset} path bytes")
