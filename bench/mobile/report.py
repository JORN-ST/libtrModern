"""Generate GitHub-ready plots and a summary from the raw Android trace."""
from pathlib import Path
from statistics import median

root = Path(__file__).resolve().parent
rows = (root / 'moto-e15.txt').read_text().splitlines()[1:]
samples = {}
for row in rows:
    run, method, batch, size, us = row.split()
    samples.setdefault((int(method), int(batch)), {})[int(run)] = float(us)
assert len(rows) == 1440 and all(set(v) == set(range(120)) for v in samples.values())
batches = [1, 8, 32, 64]
colors = ['#64748b', '#5756bc', '#007d70']
names = ['Linear scan', 'Index • 7,664 B', 'Direct • 0 extra B']


def label(x, y, text, size=17, color='#172b44', weight=500, anchor='start'):
    svg.append(f'<text x="{x}" y="{y}" text-anchor="{anchor}" font-size="{size}" '
               f'font-weight="{weight}" fill="{color}">{text}</text>')


def rect(x, y, width, height, color):
    svg.append(f'<rect x="{x}" y="{y}" width="{width:.2f}" height="{height}" rx="4" fill="{color}"/>')


def stats(m, b):
    values = sorted(samples[m, b].values())
    return median(values), values[113]


for plot, title in [('latency', 'Time to parse and resolve 256 names'),
                    ('speedup', 'Speedup over linear search')]:
    svg = ['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 960 590" font-family="Arial,sans-serif">',
           '<title>' + title + '</title>']
    rect(0, 0, 960, 590, '#f7fafc')
    label(35, 40, 'LIBTRMODERN    /    TR-181     •     MOTO E15    /    ARMv7', 16, colors[2], 700)
    label(35, 86, title, 33, weight=700)
    latency = plot == 'latency'
    for i in range(3 if latency else 2):
        m = i if latency else i+1
        rect(36+i*230, 114, 20, 14, colors[m])
        label(65+i*230, 127, names[m])
    if latency:
        label(920, 127, 'Median / P95 (µs)', anchor='end')
    for j, b in enumerate(batches):
        y = 159+j*96
        label(35, y+34, str(b), 26, weight=700)
        label(35, y+57, 'per RPC', 15)
        for m in range(3) if latency else (1, 2):
            mid, high = stats(m, b)
            ratio = stats(0, b)[0]/mid
            if latency:
                top = y+25*m
                rect(132, top, high*.176, 16, '#dae3ed')
                rect(132, top, mid*.176, 16, colors[m])
                label(920, top+14, f'{mid:,.1f} / {high:,.1f}', anchor='end')
                print(b, names[m], round(mid, 2), round(high, 2), round(ratio, 2))
            else:
                top = y+35*(m-1)
                rect(132, top, ratio*82, 25, colors[m])
                label(144+ratio*82, top+20, f'{ratio:.2f}×', 20, colors[m], 700)
    label(35, 565, '120 samples per configuration   •   3,832 paths   •   Local XML parsing + lookup, no network', 16)
    (root / (plot+'.svg')).write_text('\n'.join(svg+['</svg>','']))
