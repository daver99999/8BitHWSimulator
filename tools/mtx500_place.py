"""mtx500_place.py - where the parts of the Memotech MTX500 4000-04 computer board sit.

The chips are placed on the board's own grid: the schematic names every chip by its grid cell (U10A = number 10, letter A) and the silkscreen carries the same
grid.  From the board photos: the letters A..H run left to right along the bottom edge and the numbers run 1 (top, by the keyboard header) to 10 (bottom, where
the Z80 sits); chips lie with their long axis along the letters and pin 1 at the lower left; the edge connector runs down the left side.
Cell pitch is an estimate (PX x PY mm) fitted to the Z80 / CTC / PAL stack, so positions are good to a few mm.  Passives are not on the drawing's grid: each sits in
the gap beside the chip it first connects to (see ANCHOR), the rest are in strips above and below the board; connectors and jacks are in a strip along the top."""
import re

PX, PY = 38.0, 18.0
X0, Y0 = 20.0, 14.0
DIPW = lambda n: 15.24 if n >= 24 else 7.62

def cell(loc):
    m = re.match(r'U(\d+)([A-H])$', loc)
    return (ord(m.group(2)) - 65, int(m.group(1))) if m else None

def place(chips, names_of, base, nets):
    out, rects = {}, []
    def box(pts, g=1.2):
        xs = [p[1] for p in pts]; ys = [p[2] for p in pts]
        return (min(xs) - g, min(ys) - g, max(xs) + g, max(ys) + g)
    def hit(b):
        return any(not (b[2] < r[0] or b[0] > r[2] or b[3] < r[1] or b[1] > r[3]) for r in rects)
    def put(ref, pts):
        out[ref] = pts; rects.append(box(pts))
    centre = {}
    # chips on the grid, long axis horizontal, pin 1 lower left
    for ref in sorted(chips, key=base.sortkey):
        typ, val, n = chips[ref]
        c = cell(ref)
        if not c or n < 8: continue
        a, nn = c
        names = names_of(ref)
        pads, _ = base.pads_for('DIP-%d' % n, names, 0, 0)
        half = n // 2; wr = DIPW(n); clx, cly = wr / 2, (half - 1) * 1.27
        cx, cy = X0 + a * PX + PX / 2, Y0 + (nn - 1) * PY + PY / 2
        put(ref, [(nm, cx + (py - cly), cy - (px - clx), w, h) for (nm, px, py, w, h) in pads])
        centre[ref] = (cx, cy)
    # where does a passive belong: the first IC pin on any of its non-supply nets
    SUPPLY = {'GND', '+5V', '+12V', '-5V', '-V'}
    anchor = {}
    for name, members in nets.items():
        if name in SUPPLY: continue
        ics = [m.rsplit('.', 1)[0] for m in members if m.rsplit('.', 1)[0] in centre]
        if not ics: continue
        for m in members:
            ref = m.rsplit('.', 1)[0]
            if ref not in centre and ref not in anchor: anchor[ref] = ics[0]
    slots = {}
    def near(ref, span, h=1.6):
        names = names_of(ref); a = anchor.get(ref)
        if a:
            cx, cy = centre[a]
            for dy in (-9.0, 9.0, -11.0, 11.0, -7.0, 7.0, -13.0, 13.0):
                for k in range(-3, 4):
                    x = cx + k * (span + 2.5) * (0.7 if k else 0)
                    pts = [(names[0], x - span / 2, cy + dy, 1.6, 1.6), (names[1], x + span / 2, cy + dy, 1.6, 1.6)] if len(names) > 1 else [(names[0], x, cy + dy, 1.6, 1.6)]
                    if not hit(box(pts)): return pts
        return None
    strips = {'top': [], 'bot': []}
    top_y, bot_y = [Y0 - 14.0], [Y0 + 10 * PY + 6.0]
    xs = {'top': X0, 'bot': X0}
    def strip(ref, kind, pts_fn, w):
        pts, wd = pts_fn(xs[kind], (top_y if kind == 'top' else bot_y)[0])
        if xs[kind] + wd > X0 + 8 * PX:
            xs[kind] = X0; (top_y if kind == 'top' else bot_y)[0] += (-8.0 if kind == 'top' else 8.0)
            pts, wd = pts_fn(xs[kind], (top_y if kind == 'top' else bot_y)[0])
        xs[kind] += wd + 1.5; put(ref, pts)
    for ref in sorted(chips, key=base.sortkey):
        if ref in out: continue
        typ, val, n = chips[ref]; names = names_of(ref)
        if ref == 'J10':
            # edge connector down the left side: rows A (component side) and B, 30 fingers
            pts = []
            for nm in names:
                k = int(nm); row = 0 if k <= 30 else 1; i = (k - 1) % 30
                pts.append((nm, X0 - 14.0 + row * 4.0, Y0 + 6 + i * 5.7, 1.8, 3.0))
            put(ref, pts); continue
        if typ in ('R', 'C', 'CE', 'DIODE', 'ZENER', 'LINK', 'WIRELINK'):
            span = 10.16 if typ == 'R' else 5.08
            pts = near(ref, span)
            if pts: put(ref, pts); continue
            strip(ref, 'bot', lambda x, y, names=names, span=span: ([(names[0], x, y, 1.6, 1.6), (names[1], x + span, y, 1.6, 1.6)], span + 2), 0)
            continue
        if typ == 'CONN':
            def f(x, y, names=names, n=n):
                if n <= 9: return [(nm, x + (i // 2) * 2.54, y + (i % 2) * 2.54, 1.8, 1.8) for i, nm in enumerate(names)], (len(names) // 2 + 1) * 2.54 + 4
                return [(nm, x + (i // 2) * 2.54, y + (i % 2) * 2.54, 1.6, 1.6) for i, nm in enumerate(names)], ((len(names) + 1) // 2) * 2.54 + 4
            strip(ref, 'top', f, 0); continue
        # crystals, regulators, transistors, fuse, switch and the like
        def g(x, y, names=names):
            return [(nm, x + i * 2.54, y, 1.8, 1.8) for i, nm in enumerate(names)], len(names) * 2.54 + 4
        strip(ref, 'bot', g, 0)
    xs_ = [p[1] for pts in out.values() for p in pts]; ys_ = [p[2] for pts in out.values() for p in pts]
    ox, oy = min(xs_) - 8, min(ys_) - 8
    for ref in out: out[ref] = [(nm, x - ox, y - oy, w, h) for (nm, x, y, w, h) in out[ref]]
    return out, max(xs_) - ox + 8, max(ys_) - oy + 8
