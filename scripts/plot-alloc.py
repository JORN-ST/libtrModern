#!/usr/bin/env python3
"""Generate a dependency-free SVG from alloc_compare CSV (no plotting service)."""
import argparse
import csv
from pathlib import Path
from html import escape

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("csv", type=Path)
parser.add_argument("output", type=Path)
parser.add_argument("--subtitle", default="Synthetic 64-entry storage comparison")
args = parser.parse_args()
with args.csv.open(newline="") as file:
    rows = list(csv.DictReader(file))
if len(rows) != 12 or {(int(r["value_bytes"]), int(r["entries"])) for r in rows} != {(l, n) for l in (16, 128) for n in (0, 1, 8, 16, 32, 64)}:
    raise SystemExit("Unexpected benchmark grid")
p = ['<svg xmlns="http://www.w3.org/2000/svg" width="1200" height="850" viewBox="0 0 1200 850" role="img" aria-labelledby="title description">',
     '<title id="title">Static vs alloc: memory and update latency</title>',
     '<desc id="description">Two memory line charts and two median update and lookup latency charts for 16 and 128-byte values, from 0 to 64 entries.</desc>']
def rect(x,y,w,h,fill,rx=0):
    p.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}" fill="{fill}"/>')
def txt(x,y,text,size=16,fill="#cbd5e1",weight=400,anchor="start"):
    p.append(f'<text x="{x}" y="{y}" font-family="system-ui, sans-serif" font-size="{size}" font-weight="{weight}" text-anchor="{anchor}" fill="{fill}">{escape(str(text))}</text>')
def line(x1,y1,x2,y2,stroke="#334155",width=1):
    p.append(f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="{stroke}" stroke-width="{width}"/>')
rect(0,0,1200,850,"#0b1220",0)
txt(48,52,"libtrModern  |  STATIC vs ALLOC",35,"#f8fafc",700)
txt(48,84,args.subtitle,17)
rect(48,104,16,16,"#fbbf24",4); txt(75,118,"Fixed-capacity inline",16)
rect(310,104,16,16,"#38bdf8",4); txt(337,118,"Optional heap-backed",16)
def panel(x,y,length,memory):
    panel_w,panel_h=544,308
    rect(x,y,panel_w,panel_h,"#142136",16)
    txt(x+22,y+35,f"{length}-byte values  ·  {'Reserved storage' if memory else 'Median update + lookup'}",20,"#f8fafc",700)
    data=sorted((r for r in rows if int(r["value_bytes"])==length and (memory or r["fixed_ns"])),key=lambda r:int(r["entries"]))
    fk,ak=("fixed_bytes","alloc_bytes") if memory else ("fixed_ns","alloc_ns")
    vals=[float(r[k]) for r in data for k in (fk,ak)]
    maximum=max(vals)*1.12
    if memory: maximum=12000
    else: maximum=max(float(r[k]) for r in rows if r["fixed_ns"] for k in ("fixed_ns", "alloc_ns"))*1.12
    left,top,w,h=x+74,y+62,435,188
    for i in range(5):
        val=maximum*i/4
        yy=top+h-(h*i/4)
        line(left,yy,left+w,yy)
        label=f"{val/1024:.1f}" if memory else f"{val:.0f}"
        txt(left-10,yy+5,label,12,anchor="end")
    txt(x+20,y+59,"KiB" if memory else "ns",12)
    for i,row in enumerate(data):
        xx=left+w*i/(len(data)-1)
        txt(xx,top+h+22,row["entries"],12,anchor="middle")
    for key,color in [(fk,"#fbbf24"),(ak,"#38bdf8")]:
        coords=[(left+w*i/(len(data)-1),top+h-h*float(row[key])/maximum) for i,row in enumerate(data)]
        p.append('<polyline fill="none" stroke="'+color+'" stroke-width="3.5" stroke-linejoin="round" points="'+' '.join(f"{a:.2f},{b:.2f}" for a,b in coords)+'"/>')
        for xx,yy in coords:
            p.append(f'<circle cx="{xx:.2f}" cy="{yy:.2f}" r="5" fill="{color}" stroke="#142136" stroke-width="1.5"/>')
    txt(left+w/2,y+295,"Resident entries (categories; capacity 64)",13,anchor="middle")
panel(48,146,16,True); panel(608,146,128,True)
panel(48,470,16,False); panel(608,470,128,False)
txt(48,812,"Memory = inline struct + reserved capacities; excludes allocator overhead and transient copies.",14)
txt(48,833,"Timing = median of 7 runs × 100,000 update/get pairs; synthetic host test, not ONT throughput.",14)
p.append("</svg>")
args.output.write_text("\n".join(p)+"\n",encoding="utf-8")
