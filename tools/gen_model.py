#!/usr/bin/env python3
"""Generator modelu TR-181: XML -> C. Kontrakt: deterministyczny output,
sortowanie po sciezce, hash SHA256 modelu w naglowku, brak timestampow."""
import sys, hashlib, xml.etree.ElementTree as ET
from pathlib import Path
import re

def collect(root):
    params = []
    # model glowny Device:2.14, obiekty z base/name
    models = [m for m in root.iter('model') if not (m.get('name') or '').startswith('_')]
    objs = []
    for m in models:
        objs.extend(m.findall('object'))
    for obj in objs:
        opath = obj.get('base') or obj.get('name') or ''
        for p in obj.findall('parameter'):
            name = p.get('base') or p.get('name') or ''
            if not name:
                continue
            access = p.get('access') or obj.get('access') or 'readOnly'
            syntax = p.find('syntax')
            typ = 'string'
            if syntax is not None and len(syntax):
                typ = 'string'
            params.append((opath + name, access, typ))
    # deduplikacja po sciezce, zachowaj pierwsze
    seen = {}
    for path, access, typ in params:
        if path not in seen:
            seen[path] = (access, typ)
    return sorted(seen.items())


def main(xml_path, out_h, out_c, out_hpp=None, profile="FULL"):
    data = Path(xml_path).read_bytes()
    items = collect(ET.fromstring(data))
    if profile != "FULL":
        profiles = Path(__file__).with_name("model-profiles.txt").read_text().splitlines()
        prefixes = {k: tuple(v) for k, *v in map(str.split, profiles)}[profile]
        items = [item for item in items if item[0].startswith(prefixes)]
    if not items:
        raise ValueError("empty model")
    offset, pool, rows = 0, [], []
    for path, (access, typ) in items:
        if not re.fullmatch(r'[A-Za-z0-9_.{} -]+', path) or len(path) > 65535:
            raise ValueError(f"unsupported path: {path!r}")
        acc = 'TRM_RW' if access == 'readWrite' else 'TRM_RO'
        pool.append(f'    "{path}\\0"')
        rows.append(f'    {{{offset}, {len(path)}, {acc}, TRM_TYPE_STRING}},\n')
        offset += len(path) + 1
        if offset > 0xffffffff:
            raise OverflowError("path pool exceeds uint32_t")
    # The compiler supplies the last terminator.
    pool[-1] = pool[-1][:-3] + '"'
    values = dict(HASH=hashlib.sha256(data).hexdigest(), COUNT=str(len(items)),
                  BYTES=str(offset), POOL='\n'.join(pool), ROWS=''.join(rows))
    for ext, dest in [('h', out_h), ('c', out_c), ('hpp', out_hpp)]:
        if dest:
            template = Path(__file__).parent / 'templates' / f'model.{ext}.in'
            text = template.read_text()
            for key, value in values.items():
                text = text.replace('@' + key + '@', value)
            Path(dest).write_text(text)
    print(f"parameters={len(items)} pool={offset}")

if __name__ == '__main__':
    main(*sys.argv[1:])
