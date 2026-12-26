"""Check static GCC frames. This does not estimate whole-thread stack use."""
import sys
from pathlib import Path

limits = {"trm_codec_parse": 1024, "trm_codec_write_inform_response": 512,
          "trm_backup_save": 1024, "trm_param_path": 128, "trm_param_type": 128}
seen = set()
bad = []
for f in sorted(Path(sys.argv[1]).rglob("*.su")):
    if "CMakeFiles/trmodern" not in str(f):
        continue
    for line in f.read_text().splitlines():
        desc, size, mode = line.rsplit("\t", 2)
        name = desc.split(":", 3)[-1]
        seen.add(name)
        limit = limits.get(name, 2048)
        print(name, size, mode, limit, sep="\t")
        if int(size) > limit or mode == "dynamic":
            bad.append(name)
if not {"trm_codec_parse", "trm_codec_write_inform_response", "trm_backup_save"} <= seen or bad:
    raise SystemExit(f"missing stack reports or budget violation: {bad}")
