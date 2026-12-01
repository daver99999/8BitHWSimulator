# Validation status and standing rules (updated 2026-12-01)

Purpose of the project: troubleshoot real hardware. Netlists must be faithful and faulty-hardware behaviour must be believable. Loading programs is NOT a goal unless David says so.

## Standing rules (from David Green, daver99999)
- Never push to the original repos (zzleezz's or any other). Push only to David's own repo (origin = https://github.com/daver99999/8BitHWSimulator.git), and only when he says "push".
- Check `git remote get-url origin` before every push: the sandbox keeps resetting it to https://github.com/daver99999/pethwsimulator (GitHub redirects it, but set it back).
- Beep checks: board unpowered, meter in continuity mode, ONE check at a time, chip numbers and pin numbers, wait for G (beep) or N (no continuity) before the next. Record every answer in the machine's beep-check doc.
- Commit trailers: `Co-Authored-By: Claude Sonnet 5.5 <noreply@anthropic.com>` and `Claude-Session: https://claude.ai/code/session_01CM68eVcyQDTb5KQtPczbcw`.
- Dropped by David: CPC gate array strobe timings, Atari CTRL/BREAK keys, CPC monitor analog levels, further Atari 800 tracing, and finishing the Atari 800 CPU/personality/RAM cards and main-board leftovers (R129/R158 packs, unplaced parts): that step will never be done.

## Done (beep checks finished)
- Commodore PET 4032 / 8032 (list items 1)
- Commodore 64 ASSY 250425 (2)
- VIC-20 ASSY 250403 (3)
- Apple IIe (item 8 on the list; it is an Apple IIe, not the Apple II+) - docs/APPLE2E_BEEP_CHECKS.md
- Atari 800 - docs/ATARI800_BEEP_CHECKS.md
- TS1500, ZX80, TS2068 (earlier, see docs/TS1500.md, ZX80.md, TS2068.md)
- Amstrad CPC 464: beeps 1-55 logged in docs/CPC464_BEEP_CHECKS.md (some open reading questions remain there)

## Machines left to validate (David's list "Machines left to validate", 2026-11-22)
| # | Machine | Built from | Status |
|---|---|---|---|
| 4 | VIC-20 early board 324001 | schematic sheets a and c, from the 250403 netlist | CLOSED 2026-11-29 by David: clock path and keyboard measured; UC3 pins 9/12 and UE10 pin 3 unresolved (see below) |
| 5 | Commodore 16 ASSY 250443 | schematic 251788 (PCB 251789) | core beep checks DONE 2026-11-29 (40 checks, no mismatch); see the C16 section below |
| 6 | Commodore Plus/4 | schematic 310164 | core beep checks DONE 2026-11-30 (short plan, 38 checks); one open item (Y1) and one bead-number difference, see the Plus/4 section below |
| 7 | Commodore 128 | schematic 310378 rev 7A, placement from Open128 KiCad | beep checks skipped 2026-12-01 by David's decision (clean schematic); not measured against a real board |
| 9 | Color Computer 2 (26-3134B/3136B) | coco_motherboards KiCad PCB | beep checks done 2026-12-01 (core, ROM jumpers, keyboard, RAM, clocks) |
| 10 | Dragon 64 (issue 6 netlist; board is 48418/2 issue 2) | Dragon schematics KiCad PCB | beep checks done 2026-12-01 (short plan, 47 checks, no mismatch) |
| 11 | MC-10 | Eagle schematic (tools/mc10_sch2c.py) | beep checks done 2026-11-30 (core, keyboard, short plan); ROM fixed to 24-pin 2364, U7 bit order fixed |
| 12 | VTech Laser 200 (PAL; VZ200 twin), board "UPC" 700340, case serial V103340 | redrawn KiCad schematic of rweather/vz200-restoration (schematics/VZ200), traced by tools/vz200_sch2net.py (a copy of the Apple tracer; the Apple one is untouched) | machine added 2026-12-01 (board data and src/vz200.c, tab VTech); NOT yet beep-checked |

Routine for each: the clock path first, then the keyboard (diode order, connectors), then whatever a boot does not prove. Only boards David has in hand can be measured (ask).

### #4 VIC-20 324001: clock path from the netlist (src/vic20a_board_data.c)
- Y1 (14.31818 MHz) pin 1 = net OSC_AIN = UB9 pins 2 and 3 and R5 pin 1. Y1 pin 2 = C48 pin 1 (C48 20 pF).
- UB9 is a 74LS02 used as the oscillator: OSC_AOUT = UB9 pins 1, 5, 6, 9 and R5 pin 2. OSC_BOUT = UB9 pins 4 and 12 and C48 pin 2.
- UB9 pins 8 and 13 go to FB4 pin 2, then FB4 pin 1 = DOT_A = 6560 (UB7) pin 39. UB9 pins 10 and 11 go to FB5 pin 2, then FB5 pin 1 = DOT_B = UB7 pin 38.
- UB7 pin 35 (VIC_PHI1) -> FB10 -> PHI1 -> UC3 pin 12 (74LS02). UC3 makes CPU_PHI0 (pin 2, pulled up by R14 180R), CPU_PHI1 (pin 9) and CPU_PHI2 (pin 3) for the 6502 UE10 pins 37, 3 and 39.
- Measured 2026-11-29 on David's 324001: Y1 pin 1 to UB9 pin 2 (G). OSC_BOUT: UB9 pin 4 to pin 12 (G). OSC_AOUT: UB9 pin 1 to pins 9, 5, 6 (G). OSC_AIN: UB9 pin 2 to pin 3 (G). C48 could not be found on the board (not measured).
- **Difference from the netlist:** UB9 pins 8 and 13 (FB4 net) go to UB6/UB7 **pin 38**, and UB9 pins 10 and 11 (FB5 net) go to **pin 39** (UB7 6560). The 250403-derived netlist had them the other way round. Fixed in tools/vic20a_from_b.py (UB7 override) and src/vic20a_board_data.c; the simulated board still boots to READY (3583 BYTES FREE).
- Clock path, measured: UB7 pin 35 -> UB4 pin 11 (G). UB4 pin 10 -> UE10 pin 37 (G, via FB11). UE10 pin 39 -> UC3 pin 3 (G). UC3 pin 2 -> UE10 pin 37 (G). UC3 pin 1 -> UC2 pin 3 (G, via FB12).
- **Does NOT match the netlist:** UB7 pin 35 has no continuity to UC3 pins 11, 12 or 13; UC3 pin 12 has none to UB4 pin 11; UE10 pin 3 (6502 phase 1 out) has none to ANY UC3 pin (UC3 pin 9 included). The netlist has UC3 pin 12 on PHI1 and UC3 pin 9 on CPU_PHI1. The real wiring of UC3 pins 9, 12 and 13 is still to be found; the simulated board boots anyway.

## MTX500 (4000-04): beep checks DONE 2026-11-29 (details in docs/MTX500_NETLIST_NOTES.md)
State: netlist, grid layout, Z80 CTC / SN76489 / TMS9929A cores, pin-level machine (src/mtx500.c). It boots the OS to the BASIC Ready prompt and takes the keyboard (tests/mtx500/machine.sh). ROMs are local only: roms/mtx500/os.rom, basic.rom, assem.rom.

Measured on David's real board:
1. PAL IC4 (6A): all 14 inputs and all 4 outputs (17 /CEA to IC46 pin 22, 16 to 6B pin 11, 14 to 2B pin 3, 15 NA15 to the LK6 "4" pad). LK7 position 2 fitted.
2. RAM data-bit order confirmed D0..D7 = 5C, 2D, 3D, 4D, 4C, 5D, 2C, 3C (DRAM pin 2 to Z80 D0..D7). Chips are OKI M3732H-20RS (32K x 1).
3. VDP: RESET is pin 34 (through LK9, cap fitted); Y is pin 36 (to J13 pin 5). The netlist had these swapped; fixed.
4. Links: LK9, LK10, LK11 fitted. LK6: A14 -> R -> mux B, +5V -> mux A, NA15 not used (32K config). LK1, 2, 13, 4, 5 NOT measured (assumed from the parts list).
5. Timing chain is ORIGINAL: R14 = 680R, C6 = 68pF (October 1984 modification not done).
Open: the "4" pad of LK6 has no onward trace that I could find (NA15 unused); LK1, 2, 13, 4, 5 not measured.

Not modelled (open): video RAM RAS/CAS traffic (the 4116s are on the board but the VDP draws from its own 16K), PAL video board, tape, sound output level, DART.

### #4 VIC-20 324001: keyboard (measured 2026-11-29)
- All 16 matrix lines match the netlist: P10 pins 20..13 (ROW0..7) go to UAB1 pins 2..9 (PA0..PA7), and P10 pins 12..5 (COL0..7) go to UAB1 pins 10..17 (PB0..PB7).
- RESTORE: P10 pin 3 to UAB3 pin 40 (CA1). P10 pin 1 is ground (UE10 pin 21). P10 pin 4 is +5V (UE10 pin 8). P10 has NO pin 2 on this board (a keyed gap); the netlist's +5V on pin 2 is harmless.
- UC4 pin 4 (RAM select) to UC3 pin 4: good.
- Still open on this board: UC3 pins 9, 12 and 13 and UE10 pin 3 (see the clock path above).

### #4 VIC-20 324001: closed with open items (2026-11-29, David's call)
- Phase-1 net measured: UB7 pin 35, UB4 pin 11, UD8 pin 19, UE8 pin 19 are one net.
- NOT found, after many probes (all N): UC3 pin 12 to any other UC3, UC2, UB7 (34, 35, 36, 37) or UE10 pin; UC3 pin 9 to any UE10 pin; UE10 pin 3 to any UC3 pin or UB4 pin 11; UB7 pin 35 to any UC3 or UC2 pin. The netlist still has UC3 pin 12 on PHI1 and UC3 pin 9 on UE10 pin 3 (CPU_PHI1). The simulator needs those gate inputs wired to something (leaving them open stalls the boot at PC 119E), so where they really go is unresolved. Do not trust UC3 gates 3 and 4 until traced.
- Also not measured: C48 (not found on the board), FB10 itself.

## #5 Commodore 16 ASSY 250443 (PCB 251789-01 REV A): beep checks DONE 2026-11-29
David's board has been modified: PAL conversion (17.734 MHz crystal) and a 64K RAM mod (two HM48464P-15 in U5 and U6, a blue wire to U8 and a yellow wire to U7 from a 2-pin plug beside the RF modulator), and U4 is an M27128 EPROM (U3 is the original 318006-01). **David's call: treat the board as stock and do not check the mod.** The netlist in tools/c16_board.py (schematic 251788) is therefore unchanged and still NTSC with 4416s; the wires on U7 (probably pin 2) and U8 (probably pin 14, the +5V ties of the unused column-address inputs) were read from the photos and never measured.

Counting used for all checks: connectors at the top of the board, pin 1 of every DIP at the bottom-left, pin N at the top-left, numbers along the bottom row left to right and then along the top row right to left. CN2 (keyboard header): pin 1 at the left end, pin 20 at the right end.

All of these gave G (continuity), board unpowered:
- Clock: U1 pin 14 (CLKIN) to R7 (either leg; the crystal legs could not be reached); U1 pin 12 (phase 0) to U2 pin 1 and to U16 pin 8; U1 pin 10 (/RAS) to U5 pin 5; U1 pin 11 (/CAS) to U5 pin 16.
- MUX: U7 pin 1 to U8 pin 1; U2 pin 23 to U8 pin 1; U1 pin 9 to U8 pin 1 (the first try gave N, the retry with the probe pressed on the joint gave G: a probe contact problem, not a fault).
- Bus control: U1 pin 34 to U2 pin 2 (BA/RDY); U1 pin 35 to U2 pin 4 (AEC); U1 pin 5 to U14 pin 1 (/CS0); U1 pin 6 to U14 pin 15 (/CS1).
- Reset: U2 pin 40 to U15 pin 1; U9 pin 2 to U2 pin 40.
- Keyboard columns: CN2 pins 18, 15, 14, 17, 7, 9, 10, 3 to U1 pins 15 to 22 (COL0 to COL7).
- Keyboard rows: CN2 pins 19, 8, 12, 11, 13, 1, 16, 6 to U13 pins 2 to 9 (ROW0 to ROW7); CN2 pin 4 to U13 pin 10 (GND); U13 pin 19 to U16 pin 12 (/KEYPORT).
- Data bus: U1 pin 25 to U2 pin 38 (D0); U1 pin 32 to U2 pin 31 (D7). RAM data order: U5 pin 2 to U2 pin 38 (D0); U6 pin 2 to U2 pin 34 (D4).
- Address bus: U1 pin 3 to U2 pin 6 (A0); U1 pin 36 to U2 pin 22 (A15).
- ROM selects: U14 pin 4 to U3 pin 22 (BASIC); U14 pin 12 to U4 pin 22 (KERNAL).
- ROM latch clock: U12 pin 1 to U15 pin 9.

Not measured: the joystick, serial, cassette, power and video connectors, the crystal legs and the oscillator transistors, the mod wiring, and everything on the PAL conversion. No netlist change was needed.

## #6 Commodore Plus/4 (ASSY NO. 310163): beep checks DONE 2026-11-30 (short plan, David's call)
David's board looks stock (solder links J1 to J6 in position A). U4/U20/U21/U22/U27 etc. as in tools/plus4_board.py (schematic 310164).

Pin-1 positions found (photos of the board with the cartridge port at the top; David confirmed TED pin 1 is the end nearest the CPU):
- U1 TED and U2 CPU: pin 1 on the cartridge-side row. U1 pin 1 at the end nearest U2; U2 pin 1 at the end nearest U3. Pins 25-48 of U1 run on the ROM-side row from the modulator end back to the CPU end (pin 48 nearest the CPU).
- ROMs U23-U26 (and the vertical chips U20, U21, U22, U27, the 4164s): notch at the cartridge-port end, so pin 1 at that end, pins 1..N/2 down the left-hand row. The PLA U19 is the exception: pin 1 at the end by the J4/J5/J6 solder-link block, pins 1-14 up the right-hand row (the row nearer the RAM). Counted that way, the U19 checks beeped.
- U3 (6551): pin 1 at the end away from the CPU, cartridge-side row. U7 (7406): pin 1 at the right end on the R19 row.

All of these gave G (continuity), board unpowered:
- Clock: U1 pin 12 (phase 0) to U2 pin 1 and to U19 pin 8; U1 pin 10 (/RAS) to U19 pin 20 and to U11 pin 4; U1 pin 11 (/CAS) to U11 pin 15.
- MUX: U1 pin 9 to U2 pin 23; U19 pin 27 to U2 pin 23.
- Bus control: U1 pin 34 to U2 pin 2 (BA); U1 pin 35 to U2 pin 4 (AEC).
- Reset: U2 pin 40 to U3 pin 4; U7 pin 12 to U2 pin 40.
- ROM selects: U1 pin 5 to U20 pin 1; U1 pin 6 to U20 pin 15; U20 pin 4 to U23 pin 22 (BASIC); U20 pin 12 to U24 pin 22 (KERNAL); U20 pin 5 to U25 pin 22 (function low); U20 pin 11 to U26 pin 22 (function high).
- Keyboard: U27 pin 19 to U19 pin 12 (/KEYPORT). Columns: U1 pins 15 to 22 to the chip-side leads of beads FB49 to FB56 (all eight). Rows: U27 pin 2 to the 4th contact from the top of the keyboard header (CN8 pin 15 if pin 1 is the bottom contact); U27 pin 9 to bead FB46. Header: bead FB46 to the bottom contact (CN8 pin 1); U1 pin 15 to the 2nd contact from the top (CN8 pin 17); U1 pin 22 to the 2nd contact from the bottom (CN8 pin 2); the 3rd contact from the bottom to U27 pin 10 (ground, CN8 pin 3).
- Data bus: U1 pin 25 to U2 pin 38 (D0); U1 pin 32 to U2 pin 31 (D7); RAM data order: U11 pin 2 to U2 pin 38 (D0); U18 pin 2 to U2 pin 31 (D7).
- Address bus: U1 pin 3 to U2 pin 6 (A0); U1 pin 36 to U2 pin 22 (A15).

**Differences from the netlist / open items:**
- **Bead numbers:** U27 pin 9 (ROW7) goes to bead **FB46**, not FB48 as in tools/plus4_board.py (the netlist numbers the row beads FB41 to FB48 in row order). The pin side of the net matches the header (FB46 on CN8 pin 1 = ROW7), so only the reference designators of the row beads differ. Fixed in tools/plus4_board.py and src/plus4_board_data.c on 2026-11-30: only ROW7 = FB46 was measured; the other row beads (ROW0 FB47, ROW1 FB41, ROW2 FB42, ROW3 FB45, ROW4 FB43, ROW5 FB44, ROW6 FB48) come from the order of the beads down the column matching the header pin order, which every column bead agreed with, and are not beeped.
- **Y1 (crystal):** U1 pin 14 to a Y1 lead gave N when David tried it (CLKIN is U1.14, R7.1, Y1.1, Q2.2 in the netlist). The leads come out of the top of the can inside the shield and may have been hard to reach, or the netlist may be wrong at Y1. Not resolved; R7 and Q2 were not measured.
- Not measured (short plan): FB41 to FB45 and FB47/FB48 bead positions, columns and rows 1 to 6 at the header, address bus bits 1 to 14, data bits 1 to 6, RAM chips U12 to U17, the ROM latch (U21/U22), the user port, joystick, serial, cassette, power and video connectors.

## #11 Tandy MC-10 (board marked "MC-10", number 20261011): beep checks DONE 2026-11-30 (core)
The board has a factory NTSC fix: a 74LS32 (U20 in the netlist) piggy-backed on U12 (74LS14) with three yellow wires. Per Tandy's service manual the memory-write disable is ORed with A12 so the 4K RAM does not overlap the 16K segment; the netlist already had it as U20, so nothing was added. The oscillator and crystal sit inside the modulator shield can and were not reachable.

Pin-1 positions: U1 (6803) pin 1 at the end nearest J4, left row; pin 40 across from it. All other chips count from their pin 1 end (notch or dot), left row down, right row back up.

All of these gave G (continuity), board unpowered:
- Clock: U1 pin 3 to U13 pin 4 and to U12 pin 12 (3.579545 MHz net); U1 pin 40 (E) to U4 pin 1.
- Factory mod wires: U20 pin 1 to U12 pin 8 (/SEL); U20 pin 2 to **U3 pin 21** (A12); U20 pin 3 to U4 pin 14 (second decoder enable).
- ROM (U3): U4 pin 4 to U3 pin 20 (chip select); U2 pin 6 to U3 pin 8 (A0); U1 pin 37 to U3 pin 9 (D0).
- RAM write: U13 pin 3 to U9 pin 21.
- Keyboard: U13 pin 11 to U14 pin 15 (/KEYRD); U14 pin 3 to U1 pin 37 (D0); U1 pin 13 to J5 pin 1 (KR0); J4 pin 1 to U14 pin 2 (KB0).
- Video: U11 pin 3 to U9 pin 9 (VD0); U11 pin 22 to U9 pin 8 (VA0); U6 pin 7 to U11 pin 22 (VA0 buffer); U13 pin 6 to U11 pin 33 (VDG clock).
- Keyboard (complete): columns U14 pins 4, 6, 10, 12, 14 to J4 pins 2, 4, 5, 6, 7 (KB1 to KB5; J4 pin 3 is unused); shift U1 pin 9 to J4 pin 8; rows U1 pins 14 to 20 to J5 pins 2 to 8 (KR1 to KR7).
- Video data bus buffer U7 (74LS245): CPU side measured, each U1 data pin to its U7 pin: D0 (U1 pin 37) to U7 pin 4, D1 (36) to pin 6, D2 (35) to pin 8, D3 (34) to pin 9, D4 (33) to pin 7, D5 (32) to pin 5, D6 (31) to pin 3, D7 (30) to pin 2. Video side: U7 pin 16 to U11 pin 3 (VD0) and U7 pin 14 to U11 pin 4 (VD1); U7 pin 1 to U12 pin 6 (orientation).
- Short plan, last checks (all G): U8 pin 11 to U1 pin 35 (D2) and U8 pin 3 to U1 pin 34 (D3), so the mode latch's data bits are in the schematic's order; U2 pin 6 to U6 pin 6 (A0 to the video address buffer); U5 pin 14 to U1 pin 28 (A9); U10 pin 9 to U7 pin 16 (VD0 at the second RAM, which also supports the inferred VD0 on U7 pin 16).
- Control: U1 pin 38 (R/!W) to U12 pin 5; U12 pin 6 to U13 pin 12 (inverted write; needed the probe pressed on the joint on the second try); U1 pin 6 to U12 pin 4 (/RESET); U1 pin 22 (A15) to U4 pin 3.

**Differences from the netlist:**
- **ROM (U3):** the board has a 24-pin 2364 mask ROM (SIMB8364M), not the 28-pin TMS2564 drawn in the schematic. A12 is on pin 21 (David measured), chip select on pin 20. tools/mc10_sch2c.py now maps the schematic's symbol pads to the real 24 pins (pad n to pin n-2 for 3 to 25, supplies to pin 24 and pin 12 GND) and the MC-10 uses the shared PT_2364 part from src/parts.c (same 24-pin pinout; first built as a duplicate in mc10_chips.c, which broke the link, so that copy was removed). src/mc10_board_data.c, mc10_parts.inc regenerated; compiles.
- **U7 bit order:** the schematic has the 74LS245's bits in order (pins 2 to 9 = D7 to D0, pins 11 to 18 = VD0 to VD7). The board has them scrambled as above (David: "U1 pin 37 goes to U7 pin 4", and so on). Fixed in tools/mc10_sch2c.py (U7_A): VD0 on pin 16 and VD1 on pin 14 were measured, VD2 to VD7 (pins 12, 11, 13, 15, 17, 18) follow from the 245's pairing (pin n opposite pin 20-n) and are not beeped. The change only reorders the bits consistently, so the buffer behaves the same.
- The first R/!W check (U1 pin 38 to U13 pin 12) gave N: that was my mistake, the line goes through the inverter in U12 first (pin 38 to U12 pin 5, U12 pin 6 to U13 pin 12), both G.

Layout tidied 2026-11-30 (placement only, no net changes): the resistors, C8, X101, U19, J4/J5 and U20 moved so no two parts overlap; U20 sits beside U12 (it is piggy-backed on it on the board).

Not measured (David's call: short plan, to put the machine back together): the crystal and modulator (shield can), RAM data and address bits other than those listed, the decoder's other outputs, U18/U19, the rest of U5/U6/U8, VD2 to VD7 on U7, the cassette, expansion and video connectors.

## #9 Tandy Color Computer 2 (board number 2026 1058, 26-3127B items on the silkscreen): beep checks DONE 2026-12-01 (short plan)
IC references on the board match the netlist (IC1 6809E, IC2 SAM 74LS785, IC3 video chip XC80652P, IC4 6821 PIA, IC5 SC67331P PIA, IC8 ROM RP2D129, IC12 74LS138, IC14 to IC21 4164 RAM; IC22 and IC10/IC11 sockets are empty). The KiCad layout orientation matches the board (the overview photo is the netlist turned 90 degrees clockwise).

Pin 1 positions (silkscreen numbers on the board; David: pin 1 of IC1 is at the end by the resistors R16/R17/R18/R20/R32 and FB5, not by the QCLK/ECLK test points): IC1, IC3, IC4, IC5, IC6, IC7 and the 16-pin chips have pin 1 at the end nearest the vertical connector CN2 or the joystick jacks side (the right end of the row marked 20, 10, 1 in the overview photo), pins 21 to 40 on the row facing the ROM. The SAM IC2 is the other way round: pin 1 at the end away from R30/R31/FB4, pin 20 beside R30/R31/FB4. ROM IC8: pin 1 at the end beside C4/FB3, pin 14 beside the J2 to J5 jumpers, pins 15 to 28 on the row facing IC1 (pin 28 beside C4).

All of these gave G (continuity), board unpowered:
- Clock/bus: IC1 pin 34 (E) to IC4 pin 25 and IC5 pin 25; IC1 pin 37 (/RESET) to IC4 pin 34; IC1 pin 32 (R/W) to IC2 pin 15; IC1 pin 8 (A0) to IC2 pin 16; IC1 pin 31 (D0) to IC4 pin 33.
- Decoder: IC2 pin 27 to IC12 pin 1; IC12 pin 10 to IC4 pin 23.
- ROM: IC8 pin 10 to IC1 pin 8 (A0). Jumpers (the simulator treats J1, J3, J4, J5 as bridged between pins 1 and 2 and J2 between pins 2 and 3, and the board agrees for the four measured): J4: IC8 pin 22 (OE) to IC8 pin 14 (ground) is G and to IC12 pin 13 is N, so J4 is bridged 1-2 (OE tied to ground); J1: IC1 pin 21 (A13) to IC8 pin 26; J3: IC1 pin 19 (A11) to IC8 pin 23; J2: IC1 pin 20 (A12) to IC8 pin 2.
- Keyboard connector CN2 (pin 1 at the end nearest IC6): CN2 pin 4 to IC5 pin 4; CN2 pin 8 to IC5 pin 8; CN2 pin 16 to IC5 pin 17.
- Cartridge connector: CN1 pin 19 to IC1 pin 8 (A0).
- RAM: IC2 pin 28 to IC14 pin 5 (MA0); IC2 pin 10 to IC14 pin 3 (/WE).
- Video: IC3 pin 22 to IC2 pin 8 (DA0); IC3 pin 8 to IC14 pin 2 (data bit 0); IC3 pin 38 to IC2 pin 9 (/HS).
- Crystal: the TC1 trimmer leg furthest from its silkscreen label to IC2 pin 5 (oscillator input) and the other leg to IC2 pin 20 (ground).
- Second round (all G): the write line, pin 3 of each of IC15, IC17, IC16, IC19, IC18, IC20 and IC21, to IC14 pin 3 (all eight RAM chips on /WE). ROM chip enable: IC8 pin 20 beeps to the lead of R32 nearest IC1, so J5 is bridged between its pins 1 and 2 as the simulator assumes. ROM pin 27: IC8 pin 27 beeps to the lead of R20 nearest IC1 (its pull-up). Clocks: IC2 pin 14 to IC1 pin 34 reads 105 ohm (R11, 100 ohm) and IC2 pin 13 to IC1 pin 35 reads 99.5 ohm (R12, 100 ohm); CN1 pin 7 (Q) to IC1 pin 35 beeps.

**Differences from the netlist / simulator:**
- The keyboard connector's pin labels in src/coco2.c said 3=PA2 ... 8=NC; the netlist and the measurements say CN2 pin 3 is unconnected and pins 4 to 8 are PA2 to PA6 (PA0/PA1 on pins 1 and 2). Fixed the label table (the simulator's keyboard uses the IC5 pins directly, so behaviour did not change).
- Nothing else differed. The ROM J4 setting (grounded OE) matches the simulator.

Not measured: the crystal X1 legs, IC22 (not fitted), the joystick, serial and cassette interface chips IC6 and IC7, the rest of the keyboard and cartridge pins, the video output and RF modulator, and the power section.


## #10 Dragon 64 (Dragon Data board P/N 48418/2, ISSUE 2): beep checks DONE 2026-12-01 (short plan, 47 checks, all G)
The netlist is the KiCad "issue 6" project; David's board is an earlier issue whose silkscreen numbers differ. Chips were matched by function and by continuity.

Pin 1 positions (David's photos, board held with the cartridge slot nearest, heatsink on the right; also described in the photos rotated 90 degrees counter-clockwise, which equals the netlist frame): the chip printing is upside down in the photos and pin 1 is at the end toward the power supply on the row farthest from the cartridge slot; in the rotated view pin 1 is top left of every chip (40-pin chips: pins 1 to 20 down the left, 21 to 40 up the right). EPROM notches are on the same end. PL1 (keyboard) pin 1 is the end nearest the blue printer connector. PL7 pin 1 is the top end in the rotated view, and David could reach only the odd row (CPU side).

Silkscreen to netlist references: SAM 74LS783 IC15 = IC39; 6809E IC19 = IC38; 6847 IC12 = IC10; 6551 IC23 = IC11; keyboard PIA IC26 = IC5 (PL1 pin 1 reaches IC26 pin 2); second PIA IC35 = IC8; left EPROM (handwritten IC18) = IC34 (chip select from the 74LS00 IC11 pin 8); right EPROM (IC17) = IC37 (chip select from IC11 pin 3); 74LS138 IC33 = IC40; 74LS273 IC13 = IC20; 14069 IC9 = IC7; CD4050 IC34 = IC4; LM393 IC29 = IC2; DRAMs IC5 and IC8 sampled (netlist IC15 .. IC33 not matched one to one). The printed XL2 14.31818 crystal is the netlist's XL3.

All G, board unpowered:
- 6809E (IC19) to SAM (IC15): E (34 to 14), Q (35 to 13), R/W (32 to 15), A0 (8 to 16).
- Reset: IC19 pin 37 to the 6551 pin 4 and to PL7 pin 5.
- 6809E to 6551 (IC23): D0 to D7 (all eight, pins 31 to 24 to 18 to 25), A0, A1, A2 (pins 8, 9, 10 to 13, 14, 2), E (34 to 27), R/W (32 to 28), IRQ (3 to 26). D0 first read N on the wrong pin, then G.
- EPROMs: A12 (IC19 pin 20) to pin 2 of both; chip selects from IC11 (pin 8 to the left EPROM pin 20, pin 3 to the right EPROM pin 20); D0 (IC19 pin 31) to the left EPROM pin 11; D7 (IC19 pin 24) to the right EPROM pin 19; A13 (IC19 pin 21) to the right EPROM pin 26.
- PIAs: D0 (IC19 pin 31) to IC26 pin 33 and IC35 pin 33; A0 to IC26 pin 36; A1 to IC35 pin 35; E to IC35 pin 25; R/W to IC26 pin 21; chip selects IC33 pin 11 to IC26 pin 23 and pin 10 to IC35 pin 23.
- Keyboard: PL1 pin 1 to IC26 pin 2 (first tried on IC35: N); PL1 pin 16 to IC26 pin 17; PL1 pin 8 to IC26 pin 8.
- Video: IC12 pin 39 (CSS) to IC35 pin 13; IC13 pin 12 to IC12 pin 3 (DD0).
- RAM: SAM pin 28 (Z0) to IC8 pin 5; SAM pin 35 (Z7) to IC5 pin 9.
- Cartridge PL7 (odd row): pin 5 to IC19 pin 37 (reset); pin 11 to pin 30 (D1); pin 39 to pin 23 (A15).
- Serial: 6551 pin 10 (TXD) to IC9 pin 5 (14069).
- Sound/joystick: IC35 pin 4 (DAC0) to IC34 pin 14 (4050); IC26 pin 9 (JCMP) to IC29 pin 7 (LM393).

**Differences from the netlist:**
- Silkscreen reference numbers differ (table above); no wiring difference was found.
- The 14.31818 MHz crystal (XL3 in the netlist, labelled 14.218 MHz in the KiCad project, XL2 on the board) is an NTSC value; tools/kicad_pcb2c.py now overrides the label (VALUE_FIX) and src/dragon64_board_data.c has the same change. Timing in the simulator does not depend on the frequency.
- The netlist's XL2 (4.43 MHz) is not on David's board, and the 14.31818 crystal is as above.

Not measured: the other data, address and control lines of the CPU, SAM, PIAs, 6847 and EPROMs; the other six DRAMs; the SAM's other outputs and the 6847's other pins; the rest of the keyboard header, joystick, printer, cassette and serial connectors (PL2, PL3, PL4, PL5, PL8); the cartridge connector's even row and other odd pins; the power and RF sections; the 6551 crystal XL1; IC1, IC25, IC24 and the other glue chips.

Layout checked against the photos 2026-12-01 (src/dragon64_board_data.c): the arrangement already matched (EPROMs, CPU and SAM down the right, PL7 on the right edge, DRAM and glue in four columns, 6847 and 6551 on the left of the middle). Changed with tools/dragon_relayout.py (placement only, nets untouched; the KiCad project the data came from is issue 6 and this board is issue 2): the two PIAs (IC8 beside the 6847, IC5 beside the 6551) are stacked in one column as on the board, the 4529 (IC6) and 4069 (IC7) took their old places, C18 and C19 moved out of the PIA's way, and the unfitted alternate oscillator XL4 and crystal XL5 were moved clear of XL3 and XL1. No overlaps remain among the 249 parts.

## #7 Commodore 128: beep checks skipped 2026-12-01
David decided not to beep-check the C128, because the rev 7A schematic is clean. The netlist is from the schematic and the placement is from the Open128 KiCad layout, so nothing on this machine has been measured against a real board (a full pass would be about 400 checks, a short plan about 60). Layout from photos of a real board is still open if he wants it.

## #12 VTech Laser 200 (PAL): board data built 2026-12-01, no measurements yet
Source: rweather/vz200-restoration, schematics/VZ200 (KiCad, hierarchical sheets; the repo's VZ200.kicad_pcb is an empty stub, so there is no PCB netlist). Traced by `tools/apple2_sch2net.py` into `tools/vz200-netlist-src/vz200.net` (194 parts, 242 nets), turned into `src/vz200_board_data.c` (bd_vz200) by `tools/vz200_netlist2c.py`.

Fitted on David's board (from the photos): NEC D780C-1 Z80 (U4), MC6847P (U15), HM6116P-4 video RAM (U7), TMM2016P-2 user RAM (U102 of the schematic; the 6K daughter board's U101, U103 and U104 are left off), two 2364 mask ROMs (U9, U10), 74LS244 (U12, keyboard), 74LS245 (U14, video data), 74LS04 (U13), 74LS174 (U1), 74LS32 (U2), 74LS139 (U3), and on the PAL encoder side 74LS393, 74LS21, 74LS86, 74LS123, two 74LS390 and a 74LS00, with the TBA520 on the modulator board.

Layout (2026-12-01): chip places measured on David's photos (rotated 90 degrees counter-clockwise: edge connectors along the top, RF modulator at the left; good to a few mm), the other parts in rows below; no overlaps. The repo's layout drawing is not to scale and puts U7 in the wrong place, so it is not used. The single TMM2016 (U102) is from the photos only.

Pin 1 (David: "the notch is at the top of the chips"; in that view): vertical chips have pin 1 at the top left and are counted down the left side and up the right (U1, U2, U3, U7, U9, U10, U13, U14, U15, U102, U901, U902, U903, U904, U905, U906, U907, U908). The Z80 U4 and the 74LS244 U12 lie along x with the notch at the left and pin 1 at the bottom left (text upright; the Z80's dimple is at its left end). Left to right: the PAL timing chips and the 6847 U15 at the left, U102 (TMM2016) above U14 (74LS245) and U13 (74LS04) beside the 6847, the Z80 in the middle, U3 (74LS139), U2 (74LS32), U1 (74LS174) at the top right, and below them the HM6116 U7, U9 (27-0152-06-01) and U10 (27-0152-07-01); the 74LS244 U12 is below the Z80 beside U7; the 7805 is at the right.

Machine model (src/vz200.c, tests/vz200/machine.sh): Z80 U4 at the crystal rate (Y900 level put on U13 pin 8 as the MTX does), the 6847 U15 (the MC-10's chip model: it makes its own addresses and /MS from the 74LS139 lets the CPU have the video RAM), video RAM U7, user RAM U102, ROMs U9 and U10 as 24-pin 2364s (see the ROM paragraph below), the 74LS parts, the keyboard matrix at J903. R908-R918 (6K8, CPU address to the video RAM's DA bus) are series elements. Tested with a synthetic test program (not VTech's code; no ROM is shipped): fills the video RAM, writes the mode latch, reads the keyboard port into the user RAM; the 6847 draws the text, a held T reads FE and Q reads EF at $68FE, an open U14 pin 2 corrupts data bit 7, a removed U7 loses the screen.

Found while tracing: the tracer put the keyboard connector J903 (rotated 270 and mirrored) on no net; tools/vz200_sch2net.py (a copy of the Apple tracer, which is unchanged) rotates then mirrors, as KiCad does, which connects KR0-KR7 to J903 pins 3,2,1,4,5,8,7,6, KD0-KD5 to pins 10,12,14,11,13,9 and the power LED to pin 15. Only two-pin parts had their pin numbers swapped otherwise (no electrical difference).

Not modelled: the PAL encoder's 74LS123 U907 and TBA520 U908 (pins float), the analog parts, the RF modulator, the sound level, the cassette. The keyboard key table is from memory of the VZ200 technical documentation: the keys of `PRINT 42` + RETURN work with the real ROM, the rest are unchecked; the 6847's fetch timing is the MC-10's and is not checked against this board's gated video clock (U904/U901 chain). The PAL frame rate is a guess (71592 cycles).

Not done: beep checks.

**Screen polarity (2026-12-01):** David's real Laser 200 shows black letters on a green background. The schematic ties the 6847's INV pin (U15 pin 32) straight to data bit 6 (DD6, U15 pin 2, U7 pin 16), the same as the MC-10, and the ROM writes plain codes (bit 6 clear; space is $20, `V` is $16). The 6847 model draws that as green on dark green (INV low), so the Laser 200 sets the model's text-flip option (`coco_vdg_flip_text`, src/vz200.c) and draws black on green; the other machines are unchanged. The reason the real board does this is not known, so the beep check for it is U15 pin 32 to U7 pin 16, and a look for a gate or other part in that path (U13 gate 1, pins 1 and 2, has nothing wired to it in the schematic). If the board turns out to be wired differently, fix the generator instead of the flip.

**ROMs (2026-12-01):** David's photo shows U9 and U10 are 24-pin 2364C mask ROMs (27-0152-06-01 and 27-0152-07-01), in the lower 12 rows of 28-pin footprints. The schematic draws 28-pin 2764s; per the repo README (rweather/vz200-restoration, table of the 2364 pins) VTech remapped the footprint with bodge wires on the back. `tools/vz200_netlist2c.py` therefore makes U9 and U10 24-pin parts with the chip's own pin numbers: 1-17 A7..A0, D0-D2, GND, D3-D7; 18 A11; 19 A10; 20 /CE (/ROM0 for U9, /ROM1 for U10, from the 74LS139 U3); 21 A12; 22 A9; 23 A8; 24 +5V. The schematic's /RD does not reach the ROMs (no output enable on a 2364). This comes from the README and the photo, NOT from the meter: to be confirmed by the beep checks (the bodge wires on the back of David's board are not in any photo yet).
David's ROM images (VTech BASIC V1.2, 8192 bytes each) are in roms/laser200 under their own names: vtechv12U9.bin (U9, $0000-$1FFF) and vtechv12u10.bin (U10, $2000-$3FFF). roms/ is git-ignored. With them the board boots to "VIDEO TECHNOLOGY / BASIC V1.2 / READY" (tests/vz200/machine.sh with VZ_REAL=1) and VZ_TYPE=$'PRINT 42\n' prints 42.
