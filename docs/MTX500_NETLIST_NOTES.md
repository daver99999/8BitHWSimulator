# Memotech MTX500 (4000-04) netlist notes

Stage 1 of the MTX500 work: the netlist, a board table and a layout picture. **There is no running machine yet**: the repo has a Z80 core but no Z80 CTC,
TMS9929A or SN76489 core, and no MTX ROM images.

Source: the MTX 500/512 Service Manual, appendix 5 "Electronic circuit schematic MTX500 4000-04", sets 1 and 2 (the clean redraw), the parts list, the
Memotech Speculator schematic (edge connector pinout rows 25-30) and MEMU's memory and port map (OUT 0 = memory latch, 1/2 = VDP, 3 = tape, 4 = printer data,
5 = keyboard, 6 = sound, 7 = user port, 8-B = CTC).  Set 3 (the analog PAL video board) is not modelled.

Files: `tools/mtx500_netlist.py` (netlist, writes `tools/mtx500-netlist-src/mtx500.net`), `tools/mtx500_place.py` (grid layout),
`tools/mtx500_netlist2c.py` (writes `src/mtx500_board_data.c` and `docs/mtx500-layout-check.png`).  Parts are named by grid cell (U10A = the Z80 at 10A).

Layout: chips sit on the silkscreen grid (letters A-H left to right, numbers 1 at the keyboard header to 10 at the Z80), long axis along the letters, pin 1 lower left.
The cell pitch is estimated, so chip positions are good to a few mm; passives are placed beside the chip they connect to and are approximate.

## Open points (from the generator)

- R19/R10/R11/R20 (4 x 1K) pull-up order: read from the dots on the drawing (R19 WAIT, R10 INT, R11 NMI, R20 BUSRQ); electrically all four are the same value so it makes no difference to behaviour.
- ROM links: which positions are fitted comes from the parts list text ("LK1c, 2c, 3h, 4c, 5c, 6 (2r4c), 7 (4), 10, 11"); it was written for the 4000-04 production board.  "3h" is read as LK13 position h (the drawing has no LK3 on this sheet). The user board links must be checked against the photos.
- ROM A is taken as the 16K IC46 (it is the one enabled by CEA) and ROM B as the 8K IC45 (enabled by CE64B); the grid-to-IC numbering for these two is read from the parts list sizes, not from the silkscreen.
- PAL IC4 (PAL14L4): the drawing shows the input pins as unlabelled arrows, and the fuse map is not in the manual, so the inputs are named PAL_I<pin> and the PAL logic itself must come from the memory map / a PAL read.  LK7 fitted position is from the parts list "7 (4)".
- R0/R1/R2 wired-AND diodes: the drawing shows three 1N4148 with the cathodes toward R0/R1/R2 (bar to the left) and a common node with the 4K7 R13; gate 5B/6B arrangement read from the drawing (CE64B = NAND(NOT ROMX, PAL_O2B), GROM = NAND(PAL_O2B, ROMX)).
- The 4000-04 timing-chain modification (October 1984, manual p.44): R14 680R -> 330R and C6 68pF -> 33pF (or left out) to cure intermittent fire-ups.  The drawing shows the ORIGINAL values 680R / 68pF.  If the owner board has been modified, set those two values to match.
- 7A LS27: the second A4 label (to pin 11) and the A4 (pin 4) label on the drawing are both "A4"; the IORQ/M1/A4 gate is read as NOR(A4, NOT M1, IORQ) and the PE8T11 gate as NAND(A3, NOR(A4, A2, NOT NOR(A7,A6,A5))): CTC at ports 8-11.
- LK6 is a 4-position swap link.  Fitted "2r 4c" (parts list) is read as A14 -> mux A input (row address bit 7) and NA15 -> mux B input (column address bit 7); the 3 unfitted positions are shown open.  Verify against the board.
- Main RAM 4164 data-bit order: the drawing shows an unlabelled arrow below each chip.  Left-to-right on the drawing (5C,2D,3D,4D,4C,5D,2C,3C) is taken as D0..D7.  Needs a continuity check on the board.
- R28a is read as 470R on the drawing label "R28a 470R" and R27A as 470R (the parts list has R28a 47K); check against the board.
- TAPE-IN analog (TL081 10E, R29-R40): R29 820K is read as positive feedback to the + input; the exact node joining R29/R39/the bias divider is hard to see on the drawing.  Pin 1/5/8 are not connected.  Not needed for logic simulation; kept for fault tracing.
- Keyboard column pull-up order R5,R6,R7,R8,R1,R2,R3,R4 -> KB0..KB7 is read left to right on the drawing; all are 10K so behaviour is the same.
- SWA language switch: drawn as two switch contacts (pins 1 and 2) to 0V; a 4-pin part with the two common pins grounded is modelled.  R22/R23/R24/R25 pull-up assignment (KB8, KB9, A2, A3 lines) read left to right.
- 5A is drawn as "75LS375" but has 8 D, 8 Q, a clock and a clear: it is the 74LS273 of the parts list (IC2/IC3).  Q6 is labelled "P2"/"R2" overprinted on the drawing; it is taken as R2 (the PAL and the edge connector use R0/R2).
- 1E (OUT 4) is the printer data latch (MEMU: OUT 4 = printer data); its outputs end in unlabelled dots on the drawing and are taken as PRD0-PRD7 on J6.  4E OC pin 1 is not drawn: taken to ground.
- SN76489 5E: WE and READY (pins 5, 4) are tied together and pulled up by R41 2K2; CE (pin 6) is driven by the AND (7E) of IN 3 and that node.  C57 10uF is drawn between +5V and the chip ground pin (pin 8); AUDLO is the 0V reference.
- J6 right-hand pins 19-30 and 33 are read as the 0V returns (standard Centronics); pin 31 is not connected.
- TMS9929A: pin 33 is drawn as "-5V" but linked (LK10) to +5V; pin 36 is drawn for both RESET (left) and Y (right).  RESET is kept on 36 and Y is put on pin 34 (the 9929A luminance pin) - CHECK; the R-Y (38) and B-Y (35) pins are as drawn.  The 4116 data-bit order (4G=RD7, 4F=RD6, 5G=RD5, 5F=RD4, 6F=RD3, 7F=RD2, 7G=RD1, 6G=RD0) is read from the nesting of the drawn lines.
- TMS9929A bit naming: the drawing calls pin 17 "CD0" and ties it to D0; the VDP datasheet numbers the same pin CD7.  The drawing is followed.
- J13 (PAL video board connector): drawing sheet 1 shows R-Y -> J13/4, B-Y -> J13/3, Y -> J13/2 and audio on J13/1; sheet 3 (PAL board) shows Y on pin 5 and 0V on pin 2.  The VDP-board sheet number is used for R-Y/B-Y and the PAL-board sheet for Y (pin 5) and 0V (pin 2).
- Power supply (J9, D14-D19, REG1/REG2, Q4): J9/1 and J9/5 are drawn joined by a vertical wire in the drawing; the 4000-04 supply is modelled as two AC taps with half-wave rectifiers.  Unregulated nodes are labelled P12R / P5R.  Not needed for logic simulation.
- Supply: Q4 TIP2955 (PNP) is drawn emitter from FS1, base through R62 10R, REG2 7805 input at the base node, collector on +5V; pin order is the order used by this simulator (1=base, 2=emitter, 3=collector), not the real package.  The note on the drawing says C51 = 4700uF and C53 = 100uF are correct and the MTX Operators Manual (1000uF / 470uF) is wrong.
- Expansion edge connector rows 25-30 follow the Memotech Speculator schematic (Tony Brewer / Dave Stevenson, 2013), which lists each of the 5A outputs once: A25 CTCIEO, A26 P1, A27 P3, A28 R1, A29 /RE_CPM, A30 SER02; B25 P0, B26 P2, B27 R0, B28 R2, B29 SER01, B30 0V.  The MTX drawing repeated P1/P2 on those pins (misprint).  Row A pins 1-30 are J10.1-30 and row B pins 1-30 are J10.31-60 in this netlist.  The drawing labels pin A5/B5 "KEYWAY" (no contact).  LK12 (IE0 to the connector IEO) is shown as a 2-pad link, open (not in the parts list as fitted).  GROM on A1 is the /GROM output of 5B.
- Decoupling capacitors from the parts list (C7-C10 47nF, C16/C18/C21/C23-C27 100nF, C17 etc.) are not placed individually; the schematic does not show them.  The drawn caps C5, C6, C11, C12, C13, C14, C17, C38-C40, C49-C61 are included.

## PAL IC4: continuity results (David's board, 2026-11-29)

Measured one pin at a time, unpowered, meter on continuity. The first guess (A15 on pin 1 and so on) was wrong; these are the measured inputs:

| IC4 pin | net | measured against |
|---|---|---|
| 1 | A13 | Z80 pin 3 |
| 2 | A14 | Z80 pin 4 |
| 3 | A15 | Z80 pin 5 |
| 4 | P2 | 5A pin 16 |
| 5 | R1 | 5A pin 5 |
| 6 | R2 | 5A pin 6 |
| 7 | P1 | 5A pin 15 |
| 8 | /MREQ | Z80 pin 19 |
| 9 | /RD | Z80 pin 21 |
| 11 | +5V (LK7 position 2 is fitted, not 4) | Z80 pin 11 and IC4 pin 20 |
| 12 | P0 | 5A pin 12 |
| 13 | RECPM (port 0 bit 7) | 5A pin 9 |
| 18 | P3 | 5A pin 19 |
| 19 | R0 | 5A pin 2 (the first try said no; the second said yes) |

Not a PAL input on this board: /RFSH, /M1, /IORQ, /WR.

PAL outputs (measured 2026-11-29):
- pin 17 -> ROM IC46 (9H) pin 22 (/CEA): good.
- pin 16 -> 6B (74LS04) pin 11: good.
- pin 14 -> 2B pin 3: good.
- pin 15 -> LK6 top-left pad (silkscreen "4"): good.

LK6 on this board (photo): pads top row 4 / C / L, bottom row 2 / R / H. A wire joins 2-R (bottom-left to bottom-middle) and a diagonal wire joins the top-middle pad to H (bottom-right). The "4" pad has NO continuity to any other LK6 pad. Its onward trace was NOT found: no continuity to 74LS157 6C/6D pins 14, 2, 5, 11, to pin 9 of the 5C DRAM, or to 74LS04 6B pins 1-7. The netlist's LK6 "2r 4c" mapping is therefore unverified; keep as is until the "4" pad's destination is found.

LK6 further results (2026-11-29, all measured): the 2-R wire and the top-middle-to-H wire both make contact. Pad R -> 74LS157 6C pin 3 (1B). Pad 2 -> Z80 pin 4 (A14). Pad H -> 74LS157 6C pin 2 (1A). Top-middle pad -> Z80 pin 11 (+5V). So on this board the 6C mux input 1A is tied to +5V and 1B carries A14; NA15 (pad "4") is not jumpered into the mux. 6C pin 4 (1Y) -> pin 9 (A7) of the DRAM at 5C: good. So DRAM A7 row = +5V, A7 col = A14 on this board. Not yet measured: what 6D does.
The PAL's logic is still a behavioural model from MEMU's memory map (the fuse map is in no document).

## VDP reset pin (measured 2026-11-29)
VDP (9F) pin 36 has no continuity to either LK9 pad, Z80 pin 26 or CD4070 pin 1. VDP pin 34 beeps to BOTH LK9 pads (the jumper cap is fitted). So on this board RESET is on pin 34 (via LK9 to the main RESET net) and Y (luminance, to J13 pin 5) is on pin 36, not the other way round as first drawn. The netlist and the VDP pin string are corrected.
VDP pin 36 -> J13 pin 5 (Y): good (confirms the swap).

## Timing chain and links (measured 2026-11-29)
- R14 = 680R (blue, grey, brown) and C6 = 68pF: the ORIGINAL RAS/CAS timing chain. The October 1984 modification (330R / 33pF) was NOT done on this board.
- LK10 fitted: VDP pin 33 -> +5V (Z80 pin 11) beeps.
- LK9 fitted (cap on): VDP pin 34 beeps to both pads.
- LK11 fitted: VDP pin 12 -> GND (Z80 pin 29) beeps.
- LK6 (measured): pad 2 = A14 (Z80 pin 4); wire 2-R; R -> 74LS157 6C pin 3 (B input, column address bit 7). Top-middle pad = +5V (Z80 pin 11); wire to H; H -> 6C pin 2 (A input, row bit 7). 6C pin 4 (1Y) -> DRAM A7 (pin 9). NA15 (PAL pin 15) goes only to the unwired "4" pad.
  Consequence: DRAM row bit 7 is tied high and A15 is not used, so only 32K is addressed. The RAM parts are OKI M3732H-20RS (32K x 1): this is a 32K MTX500. The netlist LK6 wiring is corrected to this.

## Video RAM data order (measured 2026-11-29)
VDP RD7..RD0 (pins 25..32) go to pin 14 (data out) of 4G, 4F, 5G, 5F, 6F, 7F, 7G, 6G in that order: the drawing's order is right. (4G = top-right of the video RAM block, 4F = top-left, 6G = 3rd from top on the right, 7G = bottom right.)
Pin 2 (data in) of 4G did NOT beep to VDP pin 25 (twice), nor did pin 2 of any 4116: where the data-in pins go is unresolved.
