#!/usr/bin/env python3
"""vz200_netlist2c.py - turn the netlist traced from the VZ200 KiCad schematic (rweather/vz200-restoration, schematics/VZ200, traced by
tools/vz200_sch2net.py into tools/vz200-netlist-src/vz200.net) into src/vz200_board_data.c (bd_vz200).
The machine is a Laser 200 (PAL), the VZ200's twin. Its board carries ONE user RAM (the TMM2016P-2 of the photos = U102 of the schematic),
so U101 (the 6K daughter board's decoder) and U103/U104 are left off. The ICs sit where the layout drawing of the repo (photos/VZ200-PCB.png,
not to scale) puts them; the other parts are in rows below. Orientation of each chip is a first guess from that drawing, to be fixed by the
beep checks (docs/VALIDATION_STATUS.md).
Usage: tools/vz200_netlist2c.py [outdir]  (default: src)
"""
import os, re, sys
here = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, here)
import board_layout_lib as base

NOT_FITTED = {'U101', 'U103', 'U104'}
RENAME = {'Earth': 'GND'}
K = 0.25                      # mm per pixel of the layout drawing (y); x is stretched, the drawing is not to scale
KX = 0.31
# ref: (x px, y px, 'v' | 'v180' | 'h')  top-left of the chip body in the drawing
LAYOUT = {
    'U7': (310, 172, 'v'), 'U15': (224, 215, 'v'), 'U4': (494, 218, 'h'), 'U3': (813, 155, 'v'), 'U2': (853, 165, 'v'), 'U1': (893, 155, 'v'),
    'U9': (822, 293, 'v'), 'U10': (900, 293, 'v'), 'U14': (308, 345, 'v'), 'U13': (368, 345, 'v'), 'U12': (624, 400, 'h'),
    'U102': (470, 330, 'h'),
    'U902': (76, 248, 'v'), 'U903': (115, 248, 'v'), 'U905': (155, 248, 'v'),
    'U907': (55, 345, 'v180'), 'U901': (96, 345, 'v180'), 'U904': (135, 345, 'v180'), 'U906': (175, 345, 'v180'),
    'U908': (60, 100, 'h'),
}
def footprint(ref, typ, n):
    if ref in LAYOUT or typ.startswith('74') or typ in ('Z80CPU', 'MC6847', '2764', '6116_2K_x_8_Static_RAM', 'TBA520'): return 'DIP-%d' % n
    if typ == 'R' or typ == 'R_US': return 'R_Axial'
    if typ == 'R_Potentiometer': return 'CONN'
    if typ.startswith('C_Polarized'): return 'CAP_ELYT_RADIAL_P5.08mm_SMALL_RING'
    if typ in ('C', 'C_Trim'): return 'C_Disc'
    if typ.startswith('1N') or typ == 'D' or typ == 'D_Zener': return 'D_DO-35'
    if typ == 'L' : return 'L_Axial'
    if typ == 'NPN': return 'TO-92'
    if typ == 'Crystal': return 'XTAL'
    return 'CONN'

def dip(names, x0, y0, orient):
    n = len(names); half = n // 2; wr = base.dip_geom(n); pads = []
    for i, nm in enumerate(names, 1):
        if orient == 'h':       # long side along x, notch left, pin 1 bottom left
            x, y = (x0 + (i - 1) * 2.54, y0 + wr) if i <= half else (x0 + (n - i) * 2.54, y0)
        elif orient == 'v180':  # notch at the bottom: pin 1 bottom right, counting up that side
            x, y = (x0 + wr, y0 + (half - i) * 2.54) if i <= half else (x0, y0 + (i - half - 1) * 2.54)
        else:                   # notch at the top: pin 1 top left
            x, y = (x0, y0 + (i - 1) * 2.54) if i <= half else (x0 + wr, y0 + (n - i) * 2.54)
        pads.append((nm, x, y, 1.6, 1.6))
    return pads, ((half * 2.54 + 2, wr + 2) if orient == 'h' else (wr + 2, half * 2.54 + 2))

def sortkey(ref): return base.sortkey(ref)

def ref_pin_map(m, ref, table):
    """a net member 'U9.20' of the part REF moved to the chip's own pin (None: a footprint hole the chip does not use)"""
    r, pin = m.rsplit('.', 1)
    if r != ref: return m
    return '%s.%d' % (r, table[int(pin)]) if int(pin) in table else None

def main():
    outdir = sys.argv[1] if len(sys.argv) > 1 else os.path.join(here, '..', 'src')
    chips, nets = base.read(os.path.join(here, 'vz200-netlist-src', 'vz200.net'))
    for r in NOT_FITTED: chips.pop(r, None)
    # U9 and U10: the schematic draws 28-pin 2764 footprints; the board carries 24-pin 2364 mask ROMs (photo) in footprint rows 3-26, remapped by bodge wires on the
    # back (rweather/vz200-restoration README, table of the 2364 pins). Chip pin = footprint pin - 2, except the crossed ones; /RD (footprint 22) does not reach the chip.
    ROMPIN = {**{fp: fp - 2 for fp in range(3, 20)}, 23: 18, 21: 19, 20: 20, 2: 21, 24: 22, 25: 23, 28: 24}
    for ref in ('U9', 'U10'):
        typ, val, n = chips[ref]
        chips[ref] = (typ, '2364', 24)
        for name in nets:
            nets[name] = [m for m in (ref_pin_map(m, ref, ROMPIN) for m in nets[name]) if m]
    padnet, pinsof = {}, {}
    for name, members in nets.items():
        name = RENAME.get(name, name)
        members = [m for m in members if m.rsplit('.', 1)[0] not in NOT_FITTED]
        if len(members) < 2 and name.startswith('N$'): continue
        for m in members:
            ref, pin = m.rsplit('.', 1)
            padnet[(ref, pin)] = name
            pinsof.setdefault(ref, set()).add(pin)
    used = sorted(set(padnet.values()))
    netidx = {n: i for i, n in enumerate(used)}
    placed = {}
    def names_of(ref):
        typ, val, n = chips[ref]
        return base.pad_names(typ, n, pinsof.get(ref, set()))
    for ref, (px, py, o) in LAYOUT.items():
        placed[ref] = dip(names_of(ref), px * KX, py * K, o)[0]
    W, Hb = 1100 * KX, 480 * K
    # expansion and I/O connectors along the top, as the drawing shows
    top = {'P1': (290, 30), 'P2': (600, 30), 'J900': (1000, 30), 'J901': (940, 30), 'J902': (890, 30)}
    for ref, (px, py) in top.items():
        pads, _ = base.pads_for('CONN', names_of(ref), px * KX, py * K)
        if ref in ('P1', 'P2'):          # one row of pins along x, as an edge connector
            half = (len(pads) + 1) // 2
            pads = [(nm, px * KX + (i // 2) * 2.54 * 1.6, py * K + (i % 2) * 2.54, 1.6, 1.6) for i, (nm, *_r) in enumerate(pads)]
        placed[ref] = pads
    # everything else in rows below the board
    rest = [r for r in chips if r not in placed]
    xx, yy, rh = 4.0, Hb + 6, 0.0
    for ref in sorted(rest, key=lambda r: (footprint(r, chips[r][0], chips[r][2]) == 'CONN', footprint(r, chips[r][0], chips[r][2]), sortkey(r))):
        typ, val, n = chips[ref]
        fp = footprint(ref, typ, n)
        pads, (w, h) = base.pads_for(fp, names_of(ref), xx, yy)
        if xx + w > W:
            xx, yy, rh = 4.0, yy + rh + 5, 0.0
            pads, (w, h) = base.pads_for(fp, names_of(ref), xx, yy)
        placed[ref] = pads; xx += w + 4; rh = max(rh, h)
    height = yy + rh + 6
    out = ['/* vz200_board_data.c - GENERATED by tools/vz200_netlist2c.py, do not edit.\n'
           ' * VTech Laser 200 / Dick Smith VZ200 (PAL). Netlist traced from the redrawn KiCad schematic of rweather/vz200-restoration (schematics/VZ200)\n'
           ' * by tools/vz200_sch2net.py; one user RAM (U102); chip places from the repo\'s layout drawing. NOT yet checked on the real board. */\n']
    out.append('#include "board_data.h"\n\nstatic const char *const nets[] = {')
    for n in used: out.append('    "%s",' % n.replace('\\', '\\\\').replace('"', '\\"'))
    out.append('};\n\nstatic const bd_pad_t pads[] = {')
    first, comps, k = {}, [], 0
    for ref in sorted(chips, key=sortkey):
        typ, val, n = chips[ref]; first[ref] = k
        for (nm, px, py, w, h) in placed[ref]:
            net = padnet.get((ref, nm))
            out.append('    { "%s", %.2ff, %.2ff, %.2ff, %.2ff, %d },' % (nm, px, py, w, h, netidx[net] if net else -1)); k += 1
        comps.append((ref, typ, val, len(placed[ref])))
    out.append('};\n\nstatic const bd_comp_t comps[] = {')
    for ref, typ, val, n in comps:
        out.append('    { "%s", "%s", "%s", %d, %d },' % (ref, (val if val not in ('', '???') else typ).replace('"', "'"), footprint(ref, typ, n), first[ref], n))
    out.append('};\n')
    out.append('const board_data_t bd_vz200 = {\n    { 0, 0, %.0f, %.0f },\n    nets, %d, pads, %d, comps, %d };\n' % (W, height, len(used), k, len(comps)))
    path = os.path.join(outdir, 'vz200_board_data.c')
    open(path, 'w').write('\n'.join(out))
    print(path, len(comps), 'parts', len(used), 'nets', k, 'pads')

if __name__ == '__main__':
    main()
