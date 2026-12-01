#!/usr/bin/env python3
"""dragon_relayout.py - move parts in src/dragon64_board_data.c to match David's Dragon 64 board (48418/2 issue 2), whose layout
differs from the KiCad issue-6 project the data was generated from. Placement only, nets are not touched.
Usage: tools/dragon_relayout.py [src/dragon64_board_data.c]   (idempotent: each part is moved so its pad box top-left lands on the target)
- the two PIAs are stacked in one column left of the 6847 and 6551 (IC8 beside the 6847, IC5 beside the 6551), as on the board;
  the 4529 (IC6) and 4069 (IC7) take their old places;
- the unfitted alternate oscillator XL4 and crystal XL5 are put in free space (they overlapped XL3 and XL1 on the PCB)."""
import re, sys
path = sys.argv[1] if len(sys.argv) > 1 else 'src/dragon64_board_data.c'
s = open(path).read()
padre = re.compile(r'(    \{ "[^"]*", )([-\d.]+)f, ([-\d.]+)f(, [-\d.]+f, [-\d.]+f, -?\d+ \},)')
pads = [(m.start(), m) for m in padre.finditer(s)]
comps = [(m[1], int(m[2]), int(m[3])) for m in re.finditer(r'\{ "([^"]*)", "[^"]*", "[^"]*", (\d+), (\d+) \}', s[s.index('comps[]'):])]
C = {c[0]: c for c in comps}
xy = [[float(m.group(2)), float(m.group(3))] for _, m in pads]

def box(ref, m=1.2):
    _, f, n = C[ref]
    return (min(xy[k][0] for k in range(f, f + n)) - m, min(xy[k][1] for k in range(f, f + n)) - m,
            max(xy[k][0] for k in range(f, f + n)) + m, max(xy[k][1] for k in range(f, f + n)) + m)

def move(ref, tx, ty):
    _, f, n = C[ref]
    dx = tx - min(xy[k][0] for k in range(f, f + n)); dy = ty - min(xy[k][1] for k in range(f, f + n))
    for k in range(f, f + n): xy[k][0] += dx; xy[k][1] += dy

def hit(a, b, m=0.0):
    return a[0] < b[2] - m and b[0] < a[2] - m and a[1] < b[3] - m and b[1] < a[3] - m

b6, b7 = box('IC6', 0), box('IC7', 0)
old5, old8 = box('IC5', 0), box('IC8', 0)
move('IC8', 75.0, 77.47); move('IC5', 75.0, 134.0)
move('IC6', 45.0, old5[1]); move('IC7', 58.0, old5[1])


def nearest_free(ref):
    # smallest move from where the part is now that clears every other part
    x0, y0 = box(ref, 0)[0], box(ref, 0)[1]
    for r in range(0, 60):
        for dy in range(-r, r + 1):
            for dx in range(-r, r + 1):
                if max(abs(dx), abs(dy)) != r: continue
                move(ref, x0 + dx, y0 + dy)
                b = box(ref, 1.5)
                if not any(hit(b, box(o, 1.2)) for o in C if o != ref and o[0] != 'M'):
                    return
    raise SystemExit('no room for ' + ref)


for ref in ('C18', 'C19'):
    nearest_free(ref)
for ref in ('XL4', 'XL5'):
    w, h = box(ref, 0)[2] - box(ref, 0)[0], box(ref, 0)[3] - box(ref, 0)[1]
    done = False
    for ty in range(2, 190, 2):
        for tx in range(120, 245, 2):
            move(ref, tx, ty)
            b = box(ref, 1.5)
            if not any(hit(b, box(r, 1.2)) for r in C if r != ref and r[0] != 'M'):
                done = True; break
        if done: break
    print(ref, 'placed at', tx, ty)
out, last = [], 0
for (st, m), (x, y) in zip(pads, xy):
    out.append(s[last:st]); out.append('%s%.2ff, %.2ff%s' % (m.group(1), x, y, m.group(4))); last = m.end()
out.append(s[last:])
open(path, 'w').write(''.join(out))
refs = [c for c in C if c[0] != 'M']
ov = [(a, b) for i, a in enumerate(refs) for b in refs[i + 1:] if hit(box(a), box(b), 0.3)]
print('overlaps:', ov)
