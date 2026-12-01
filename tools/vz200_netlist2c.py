#!/usr/bin/env python3
"""vz200_netlist2c.py - turn the netlist traced from the VZ200 KiCad schematic (rweather/vz200-restoration, schematics/VZ200, traced by
tools/vz200_sch2net.py into tools/vz200-netlist-src/vz200.net) into src/vz200_board_data.c (bd_vz200).
The machine is a Laser 200 (PAL), the VZ200's twin. Its board carries ONE user RAM (the TMM2016P-2 of the photos = U102 of the schematic),
so U101 (the 6K daughter board's decoder) and U103/U104 are left off. The ICs sit where David's photos put them (measured centres, see LAYOUT); the other parts are in rows below.
Pin 1 is top left on the vertical chips (notch at the top, as David says) and bottom left on the Z80 and the 74LS244 (docs/VALIDATION_STATUS.md).
Usage: tools/vz200_netlist2c.py [outdir]  (default: src)
"""
import os, re, sys
here = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, here)
import board_layout_lib as base

NOT_FITTED = {'U101', 'U103', 'U104'}
RENAME = {'Earth': 'GND'}
# Chip places measured on David's photos (rotated 90 degrees counter-clockwise, the view with the edge connectors along the top and the modulator at the
# left; 2026-12-01). Centres in pixels of the first photo's frame, 15.7 pixels per mm (a 40-pin DIP is 52 mm long). Good to a few mm.
# Orientation: 'v' = vertical, notch at the top, pin 1 top left, pins counted down the left side (David: "the notch is at the top of the chips");
# 'h' = lying along x, notch at the left, pin 1 bottom left (the Z80 and the 74LS244, text upright).
PPM = 15.7
LAYOUT = {
    'U15': (818, 929, 'v'), 'U102': (1150, 636, 'v'), 'U14': (1106, 1106, 'v'), 'U13': (1355, 1178, 'v'),
    'U905': (560, 780, 'v'), 'U903': (395, 824, 'v'), 'U902': (221, 824, 'v'),
    'U907': (80, 1217, 'v'), 'U901': (255, 1217, 'v'), 'U904': (425, 1228, 'v'), 'U906': (590, 1200, 'v'),
    'U908': (300, 500, 'v'),
    'U4': (2157, 598, 'h'), 'U12': (2430, 1262, 'h'),
    'U3': (2920, 477, 'v'), 'U2': (3108, 477, 'v'), 'U1': (3285, 455, 'v'),
    'U7': (2787, 1052, 'v'), 'U9': (3119, 1052, 'v'), 'U10': (3429, 1052, 'v'),
}
# connectors and other parts with a place: ref: (x px, y px) of the first pin
PLACE = {'P1': (807, 100), 'P2': (1810, 100), 'J903': (1750, 1235), 'U900': (3690, 1290)}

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
    for ref, (cx, cy, o) in LAYOUT.items():
        n = chips[ref][2]; half = n // 2; wr = base.dip_geom(n); span = (half - 1) * 2.54
        x, y = cx / PPM, cy / PPM
        x0, y0 = (x - wr / 2, y - span / 2) if o == 'v' else (x - span / 2, y - wr / 2)
        placed[ref] = dip(names_of(ref), x0, y0, o)[0]
    W, Hb = 3850 / PPM, 1480 / PPM
    for ref, (px, py) in PLACE.items():
        pads, _ = base.pads_for(footprint(ref, chips[ref][0], chips[ref][2]), names_of(ref), px / PPM, py / PPM)
        if ref in ('P1', 'P2'):          # an edge connector: two rows of pins along x
            pads = [(nm, px / PPM + (i // 2) * 2.54 * 1.6, py / PPM + (i % 2) * 2.54, 1.6, 1.6) for i, (nm, *_r) in enumerate(pads)]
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
           ' * by tools/vz200_sch2net.py; one user RAM (U102); chip places measured on David\'s photos. NOT yet checked on the real board. */\n']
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
