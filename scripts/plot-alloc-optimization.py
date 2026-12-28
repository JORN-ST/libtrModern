#!/usr/bin/env python3
"""Aggregate 3 alternating runs per revision and render an SVG report."""
import argparse
import csv
import statistics
from pathlib import Path
from html import escape

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("directory", type=Path)
parser.add_argument("--subtitle", default="Same-host capacity-reuse comparison")
args = parser.parse_args()
data = {}
grid = {(n, l) for n in (0,1,8,16,32,64) for l in (16,128)}
for label in ("before", "after"):
    for rep in range(1,4):
        with (args.directory / f"{label}-{rep}.csv").open(newline="") as stream:
            rows = list(csv.DictReader(stream))
        keys = {(int(r["entries"]), int(r["value_bytes"])) for r in rows}
        if len(rows) != 12 or keys != grid:
            raise SystemExit("Incorrect grid")
        for r in rows:
            key = (int(r["entries"]), int(r["value_bytes"]))
            data.setdefault((label,key),[]).append(r)
summary=[]
for n,l in sorted(grid,key=lambda x:(x[1],x[0])):
    row={"entries":n,"value_bytes":l}
    for label in ("before","after"):
        rs=data[(label,(n,l))]
        for metric in ("fixed_bytes","alloc_bytes"):
            vals={int(r[metric]) for r in rs}
            if len(vals)!=1: raise SystemExit("Memory measurement inconsistent")
            row[f"{label}_{metric}"]=vals.pop()
        if n:
            for metric in ("fixed_ns","alloc_ns"):
                row[f"{label}_{metric}"]=statistics.median(float(r[metric]) for r in rs)
        else:
            row[f"{label}_fixed_ns"]=row[f"{label}_alloc_ns"]=""
    row["speedup"]=round(row["before_alloc_ns"]/row["after_alloc_ns"],4) if n else ""
    row["latency_reduction_pct"]=round(100*(1-row["after_alloc_ns"]/row["before_alloc_ns"]),2) if n else ""
    summary.append(row)
with (args.directory/"summary.csv").open("w",newline="") as stream:
    writer=csv.DictWriter(stream,fieldnames=list(summary[0]),lineterminator="\n")
    writer.writeheader(); writer.writerows(summary)
p=['<svg xmlns="http://www.w3.org/2000/svg" width="1200" height="840" viewBox="0 0 1200 840" role="img" aria-labelledby="title description">',
   '<title id="title">libtrModern allocation reuse benchmark</title>',
   '<desc id="description">Before and after update and lookup latency and speedup for sixteen and 128-byte values, using a fixed-capacity reference.</desc>']
def rect(x,y,w,h,fill,rx=0): p.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}" fill="{fill}"/>')
def txt(x,y,t,size=16,fill="#cbd5e1",weight=400,anchor="start"):
    p.append(f'<text x="{x}" y="{y}" font-family="system-ui, sans-serif" font-size="{size}" text-anchor="{anchor}" font-weight="{weight}" fill="{fill}">{escape(str(t))}</text>')
def line(x1,y1,x2,y2,stroke="#334155",width=1):
    p.append(f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="{stroke}" stroke-width="{width}"/>')
rect(0,0,1200,840,"#0b1220")
txt(45,50,"libtrModern  |  ALLOCATION REUSE",35,"#f8fafc",700)
txt(45,81,args.subtitle,17)
series=[("before_alloc_ns","#fb923c","Alloc before"),("after_alloc_ns","#38bdf8","Alloc after"),("after_fixed_ns","#a3e635","Fixed reference")]
for i,(_,color,label) in enumerate(series):
    rect(45+i*260,101,16,16,color,4); txt(68+i*260,115,label,15)
max_latency=max(float(r[k]) for r in summary if r["entries"] for k,_,_ in series)*1.12
max_speed=max(1.0,max(float(r["speedup"]) for r in summary if r["entries"]))*1.12
def panel(x,y,length,speed=False):
    rect(x,y,542,310,"#142136",16)
    txt(x+22,y+34,f"{length}-byte values  ·  {'Speedup' if speed else 'Update + lookup latency'}",20,"#f8fafc",700)
    rows=[r for r in summary if r["value_bytes"]==length and r["entries"]]
    left,top,w,h=x+70,y+62,438,185
    maximum=max_speed if speed else max_latency
    for i in range(5):
        val=maximum*i/4; yy=top+h-h*i/4
        line(left,yy,left+w,yy)
        txt(left-10,yy+4,f"{val:.1f}×" if speed else f"{val:.0f}",12,anchor="end")
    for i,r in enumerate(rows):
        xx=left+w*i/4
        txt(xx,top+h+22,r["entries"],12,anchor="middle")
    if speed:
        yy=top+h-h/maximum
        line(left,yy,left+w,yy,"#94a3b8",1.4)
        for i,r in enumerate(rows):
            xx=left+w*i/4
            height=h*float(r["speedup"])/maximum
            rect(xx-21,top+h-height,42,height,"#38bdf8",4)
            txt(xx,top+h-height-8,f'{r["speedup"]:.2f}×',13,"#e2e8f0",600,"middle")
    else:
        for key,color,_ in series:
            points=[(left+w*i/4,top+h-h*float(r[key])/maximum) for i,r in enumerate(rows)]
            p.append(f'<polyline fill="none" stroke="{color}" stroke-width="3" points="'+' '.join(f"{a:.2f},{b:.2f}" for a,b in points)+'"/>')
            for xx,yy in points: p.append(f'<circle cx="{xx:.2f}" cy="{yy:.2f}" r="4.5" fill="{color}"/>')
        txt(x+14,y+60,"ns",12)
    txt(left+w/2,y+292,"Resident values (categorical)",13,anchor="middle")
panel(45,140,16); panel(608,140,128)
panel(45,466,16,True); panel(608,466,128,True)
txt(45,807,"Each point: median of 3 runs, each 7 × 100,000 update/get pairs; same benchmark source.",14)
txt(45,828,"Speedup = baseline latency / optimized latency; no physical ONT/ARM performance claim.",14)
p.append("</svg>")
(args.directory/"optimization.svg").write_text("\n".join(p)+"\n",encoding="utf-8")
