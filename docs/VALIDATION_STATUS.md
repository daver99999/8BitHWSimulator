# Validation status and standing rules (updated 2026-11-28)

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
| 6 | Commodore Plus/4 | schematic 310164 | not started |
| 7 | Commodore 128 | schematic 310378 rev 7A, placement from Open128 KiCad | not started |
| 9 | Color Computer 2 (26-3134B/3136B) | coco_motherboards KiCad PCB | not started |
| 10 | Dragon 64 (issue 6) | Dragon schematics KiCad PCB | not started |
| 11 | MC-10 | Eagle schematic (tools/mc10_sch2c.py) | not started |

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
