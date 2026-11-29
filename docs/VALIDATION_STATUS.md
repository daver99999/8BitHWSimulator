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
| 4 | VIC-20 early board 324001 | schematic sheets a and c, from the 250403 netlist | IN PROGRESS: check 1 asked, no answer yet |
| 5 | Commodore 16 ASSY 250443 | schematic 251788 (PCB 251789) | not started |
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
- **Check 1 (waiting for G or N): Y1 pin 1 to UB9 pin 2, expected G.**

## MTX500 (4000-04): built and pushed; the checks are NEXT
State: netlist (170 parts, 270 nets), grid layout, Z80 CTC / SN76489 / TMS9929A cores, pin-level machine (src/mtx500.c). It boots the OS to the BASIC Ready prompt and takes the keyboard (tests/mtx500/machine.sh). Pushed as commits up to de97095 on branch ts2068-support. ROMs are local only: roms/mtx500/os.rom, basic.rom, assem.rom.

Checks still to do on David's real board:
1. DONE 2026-11-29: PAL IC4 (grid 6A) INPUT pins measured, see docs/MTX500_NETLIST_NOTES.md (LK7 position 2 is fitted). STILL TO DO: the four OUTPUT pins (17, 16, 15, 14). Old text: PAL IC4 input wiring was INFERRED (the drawing has bare arrows, the fuse map is in no document). Continuity, expected G:
   - IC4 pin 1 to Z80 IC7 pin 5 (A15)  <- first check
   - IC4 pin 2 to Z80 pin 4 (A14); pin 3 to Z80 pin 3 (A13); pin 4 to Z80 pin 19 (/MREQ)
   - IC4 pin 5 to 74LS273 5A pin 9 (RECPM, port 0 bit 7); pins 6, 7, 8 to 5A pins 2, 5, 6 (R0, R1, R2)
   - IC4 pin 9 to Z80 pin 28 (/RFSH); pin 11 to ground (LK7 position 4)
   - IC4 pins 12, 13, 18, 19: find out what they reach (the model does not use them)
   - outputs: pin 17 /CEA to IC46 pin 22; pin 16 to 6B pin 11; pin 15 NA15 to LK6; pin 14 to 2B pin 3
2. The 4164 data-bit order (which RAM chip is which data bit; the netlist assumes left to right = D0..D7).
3. VDP pin 36 (RESET) versus pin 34 (Y): which pin is which on the real chip/board.
4. Which links are fitted (LK1c, 2c, 13h, 4c, 5c, 6 (2r 4c), 7 (4), 10, 11 are assumed from the parts list).
5. Whether the October 1984 timing-chain modification was done (R14 680R -> 330R, C6 68pF -> 33pF or removed).

Not modelled (open): video RAM RAS/CAS traffic (the 4116s are on the board but the VDP draws from its own 16K), PAL video board, tape, sound output level, DART.
