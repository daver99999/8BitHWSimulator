# Changelog

What changed in each release of 8bit-hw-simulator, newest first.
Changes not yet in a release are under "Unreleased".

This project is AI-generated: the code and these notes were written with
Claude (Anthropic's AI), directed and tested by zzleezz (and, for the Commodore
PET, by David Green, github.com/daver99999). It started as antirez's
[c64-hw-simulator](https://github.com/antirez/c64-hw-simulator).

## Unreleased

- Memotech MTX500 (4000-04), stage 1 (David Green): netlist typed from the service manual schematic (170 parts, 279 nets), board table and a layout picture on the board grid.
  Open points are in docs/MTX500_NETLIST_NOTES.md.
- New chip cores for the MTX, each with a unit test in tests/chips: chips/z80ctc.h (Z80 CTC: timer and counter modes, prescalers, interrupt priority and RETI),
  chips/sn76489.h (SN76489AN: three tones at clock / (32 x N), 2 dB attenuation, 15 bit noise) and chips/tms9929.h (TMS9929A: CPU ports, status and /INT, Graphics I / II,
  Text and Multicolor modes, sprites with the 5S and coincidence flags, 342 x 313 pixel-clock frame). Not yet wired into a machine.

- Memotech MTX500 (4000-04), stage 2 (David Green): the pin level machine (src/mtx500.c, `--machine mtx500`). Z80, Z80 CTC, TMS9929A, SN76489A, the PAL and the two ROMs are pin level
  models; the 74LS decoders/latches, the eight 4164s with the RAS/CAS timing chain (RC delays one step each), the 74LS193 clock divider, the CD4070 reset gate and the keyboard matrix are
  the netlist's own. It boots the OS to the BASIC "Ready" prompt (tests/mtx500/machine.sh, boot.c). ROMs: roms/mtx500/os.rom, basic.rom, assem.rom (8192 bytes each, not shipped).
  The PAL IC4's input wiring is INFERRED (pins 1-9 to A15, A14, A13, /MREQ, RELCPMH, R0-R2, /RFSH) and its logic is the MTX memory map: the fuse map is in no document. Not modelled: the video RAM's
  RAS/CAS traffic (the VDP draws from its internal 16K), the PAL video board, tape, sound output level, the DART.
- **CPC 464 tape port checked.** `SAVE` raises the motor line (PC4, Q101) when a key is pressed at the REC/PLAY prompt and, after the ROM's start-up wait, writes the tape signal on WRDATA (`tests/cpc464/tape.c`; an open IC107 pin 12 stops it). Reading a tape is not built: RDDATA (IC107 pin 25) is not driven.

- **CPC 464 printer port checked.** With BUSY held low, `PRINT #8,"A"` puts `A`, CR, LF on PRN pins 2-8 with a /STROBE for each through IC112, IC106 and IC110, and faults on those chips change the bytes as expected (`tests/cpc464/printer.c`, results in `docs/FAULT_TESTS.md`). With BUSY left high (no printer) the command waits and nothing is strobed.

- **CPC 464 gate array checked against the CPCWiki page.** Three fixes: the interrupt after a VSYNC (two HSYNCs later) is now requested only when the counter is below 32 (it was the other way round); a mode change takes effect at the next HSYNC (it was at once); and the undocumented mode 3 draws 160x200 in four colours (it was drawn like mode 2). Checked and unchanged: the counter (52 HSYNCs, 6 interrupts a frame, 300 Hz: `tests/cpc464/intrate.c`), the reset of bit 5 on the acknowledge, RMR bit 4, the PENR/INKR/RMR decoding, the ROM enables, the mode 0, 1 and 2 pixel bit order and all 32 hardware colours.

- **AY-3-8912: tones were an octave low.** The core counted the tone period at f/16 and toggled once per period, so the pitch came out at f/(32 x period) instead of the datasheet's f/(16 x period). The tone counters now run at f/8 (noise and envelope stay at f/16). This changes the pitch on the TS2068 too: a period of 284 on the CPC's 1 MHz clock now gives 220 Hz (88 edges in 10 frames).

- **Amstrad CPC 464 (Amstrad tab): first release.** `--machine cpc464`, or the new Amstrad tab. Built at pin level from the CPC 464 board's netlist (`tools/cpc464_netlist2c.py`): the Z80, the gate array (IC116) with its video, ROM select and interrupt timing, the 6845 CRTC, the 8255 PPI, the AY-3-8912 sound chip's bus side, the 64K of DRAM, the 32K ROM and the keyboard matrix. It boots to the BASIC `Ready` prompt and takes the keyboard. The gate array only counts the 16 MHz edges that reach its XTAL pin (pin 8), so a removed or dead IC125 stops the board. The parts are placed from an overview photo of a real board (`tools/cpc464_place.py`; chips and connectors are good to 1-2 mm, R600, R601, RX1 and some capacitor labels are approximate). The joystick port J102 works (keypad 8/2/4/6, 0 and 5; `JOY(0)` reads right) and the keypad digits are the f0 to f9 keys. The AY's channel pins (A pin 5, B pin 4, C pin 1) now carry the tones as logic levels, so a probe or the logic analyser sees them on SND_A, SND_B and SND_C (`tests/cpc464/sound.c`); nothing is played. Not built: the sound's analog levels and the monitor's analog levels. `docs/CPC464_BEEP_CHECKS.md` lists the continuity checks. Put `cpc464.rom` (32K, OS and BASIC) in `roms/cpc464`.

- **Fault test lists for the CPC 464 and the Atari 800.** `tests/faultrun.c` runs one machine with faults from the command line and prints the CPU's PC and whether the picture has anything on it; `docs/FAULT_TESTS.md` has the results for both machines. They show what the simulator does for each fault, not what a real faulty board does.

- **Keymaps for the Atari 800 and the CPC 464.** `docs/KEYMAPS.md` lists the PC key that types each machine key, and the keys that are not mapped (the Atari's CTRL and BREAK, some CPC keys).

- **Atari 800: the boards are drawn where the parts are.** The CPU card is placed from photos of a real card; the main board, the personality board and the RAM boards from the Field Service Manual's silkscreen drawings (not to scale, so good to a few mm; the nine parts the drawing does not name sit in a strip under the main board). The main board's pads were overlaid on the manual's page (`docs/atari800-mainboard-placement-check.png`): the chips, slots, jacks and the resistor and capacitor columns fall inside their drawn outlines to 1-2 mm; the resistor packs R129 and R158 are only approximate. The netlist is unchanged and the machine boots as before.

- **Atari 800 (motherboard CO14175 Rev A).** `--machine atari800`. Built at pin level from the Field Service Manual Section 2 schematics: the motherboard, the CPU board (6502, ANTIC, GTIA, clock gating), the personality board (OS ROM, address decode) and three 16K RAM boards (4116 DRAMs with their RAS/CAS multiplexing), generated by `tools/atari800_netlist.py` and `tools/atari800_netlist2c.py`. ANTIC, GTIA and POKEY are written for this board (`src/atari800_chips.c`): display list and refresh DMA with the 6502 halted, players, missiles and priority, the keyboard scan, timers and IRQs. It boots the rev B OS to the Memo Pad screen and takes the keyboard; with the BASIC ROM plugged into the left cartridge slot (J109) it reaches `READY`. The purpose is to troubleshoot the board, not to load programs: the only thing it loads is an 8K cartridge ROM. The 4116s lose a row that gets no /RAS for 16 ms (off by default for the other machines, switched on by the Atari 800; `dram_set_decay`), and ANTIC now puts a refresh row counter on A0-A6 during its nine refresh cycles a line. The video, chroma and sound networks, the controller ports, the oscillator and the RF stage are netted for continuity only, the serial bus is not simulated. The netlist has 26 places where the print was not clear; `docs/ATARI800_BEEP_CHECKS.md` lists the continuity checks. Engine changes: the part limit is 512 (was 256) and the 4116 model handles a late write (/WE falling after /CAS). Put the ROMs in `roms/atari800`.

- **VIC-20 250403: continuity checks recorded.** `docs/VIC20.md` lists what was beeped out on a real board (the A11 and 6522 select fixes, the keyboard connector, the colour RAM data lines) and what was not.
- **PET: the keyboard connector is J5.** On David Green's board the keyboard is J5 and J8 is the power connector; the logic diagram calls the keyboard J8. The netlist, the board drawing and the part list now say J5. The supply connector J7 stays a pseudo connector. `docs/PET.md` also lists the continuity checks made on his 4032 wired as an 8032.
- **TS2068: the daughterboard is drawn where it is.** U5 and U21 are placed on the daughterboard (top right of the 03D, over the SCLD's right side) instead of in the row below the board, and CR27, CR28 and R74 sit on its spare pads (a guess). Positions are read from a photo and good to a few mm; only R75 is still below the board.
- **TS2068: U5's output enable and U21 follow the schematic.** U5's /OE was tied to TS and U21 was a spare. Now U5's /OE is the diode OR of TS (CR27) and U21 pin 11 (CR28) with R74 pulling it low, and U21 is wired as on the schematic: U5 is also turned off by a write with /ROSCS or /BE active. The healthy machine is unchanged (same boot, same screen). A bad CR27 now leaves U5 on all the time and spoils the display; the other faults on that node (CR28, U21) only matter when the dock bank is written. Taken from the schematic only (pages 360 and 361), nothing beeped on a board; the H and G links are taken as fitted.

- **TS2068: parts placed from a photo of a real 03D board.** The ICs, the SCLD, J4-J6, J9, Y1, the diodes CR6-CR23, R41, R42, R44 and Q7 are placed where the photo shows them (before: the manual's layout drawing). The netlist is unchanged; the machine boots as before.

- **TS2068: the cartridge dock J4 is the real 64 contact connector.** It was a 36 pin connector read from a crop of the schematic. It is now the dock's 32 positions on a B (solder) and an A (component) side, from the Technical Manual pin list (both ends of both sides are ground): the address and data buses, /MREQ /IORQ /RD /WR /M1 /RFSH, INT, NMI, HALT, BUSAK, WAIT, BUSRQ, RESET, EXROM, ROSCS, BE, +5V, ground and the speaker/tape line. The Z80's /HALT and /BUSAK are now wired to it. The analog and video pins are not connected. The SCLD (U3) pins were beeped out on a real 03D board (noted in `docs/TS2068.md`).

- **ZX80 (Issue 2 board): parts placed from a photo, bad crystal stops the clock, fault test list.** The board is a Sinclair ZX80 Issue 2. Every part (the ICs, resistors, diodes, capacitors and X1) is placed where a whole-board photo shows it, by its silkscreen label; the placement used to come from an Issue 3 scan. A bad, removed or open X1 now stops the oscillator (X1 was missing from the machine's crystal list, so it could not be faulted): the Z80 stays in reset and there is no picture. The Z80 clock path (IC1 pin 6 to IC15 pins 10 and 12 and R20) was beeped out on the real board; the booting machine proves the buses, and the keyboard diodes' address lines (D3-D10) were beeped out. `tests/zx80-faults.sh` lists the likely faults with the symptoms expected from the circuit; they were not checked on a real board (several cannot be made on one).

- **TS1000/ZX81 and TS1500: a bad crystal stops the clock.** X1 was assumed to always oscillate. A removed X1, a bad X1 (open, short) or an open leg of X1 now stops the ULA clock, so the CPU stops and the picture is lost, as on the real boards. `tests/ts1500-faults.sh` lists the TS1500's likely faults with the symptoms expected from the circuit; they were not all checked on a real board (several cannot be made on one).

- **TS1500: netlist checked against a real board.** The Z80's CLK is on U5 pin 58 (not 57), the keyboard diodes go to the address lines in a different order from the schematic (J6 pins 1-8 to A11 A10 A9 A12 A13 A8 A14 A15), DRAMs U15 and U13 are data bits 5 and 7, U5 pin 18 is on GND, R24 is 1K. The Z80, U6, U3, U2, J5 and the U5 outputs were beeped out; `docs/TS1500.md` lists what is checked and what is not. `tests/ts1500.sh` covers boot and typing. The parts are placed by silkscreen label from close-up photos of the board.

- **TS1000 Issue 3: keyboard connectors checked on a real board.** R43-R47 are on KB1 pins 1-5 in order, and KB2 pin n is on diode Dn (not in address order as assumed). The keyboard matrix now takes its KB2 pin per half row from a table (Issue 3: measured; Issue 1: from the layout drawing, not checked).

- **TS1000/ZX81 Issue 3: parts placed from a photo, R35-R42 measured.** Every part (the resistors, capacitors, diodes, jacks, modulator and connectors) is now placed where a top photo of an Issue 3 board shows it, drawn in the photo's orientation. R35-R42 are on the data lines measured with a meter on a real board (R35 D6, R36 D5, R37 D4, R38 D7, R39 D0, R40 D1, R41 D3, R42 D2; R40/R41 are an assumed order).

- **TS1000/ZX81 Issue 1 board (Timex tab).** `--machine ts1000i1`, or the Timex tab's board choice. The same SRC 049 circuit as the Issue 3, with the Issue 1's resistor packs RP1 (data lines) and RP3 (keyboard columns) in place of R35-R47, and the parts placed from photos of a US Issue 1 board (edge connector at the top). The photo board's composite video mod, 32K RAM and switching regulator are not drawn. Generated by `tools/ts1000i1_netlist2c.py`. RP1, RP3, KB1/KB2 (KB2 pin 1 at the right end, on D8) and the diodes' address lines were checked on a real Issue 1 board with a meter.

- **TS1000/ZX81 fixes.** A second key press froze the CPU for good: the /WAIT transistor TR1 was not re-evaluated when /NMI went high. The monitor now loses the picture when the TV (modulator) pin is broken or the ULA stops making frames (a dark screen, as on the real board), and shows snow only when there is no signal. Headless typing on the ZX81 needs `C64HW_KEYFRAMES` (the ROM debounces keys); `tests/ts1000.sh` covers boot and typing.

- **MC-10 (Radio Shack tab): first release.** `--machine mc10` or `--board mc10`, or the Radio Shack tab's board choice next to the Color Computer 2. Built at pin level from the Eagle schematic of the MC-10, read by the new `tools/mc10_sch2c.py`. New models: a cycle accurate MC6803 core (`chips/m6803.h`, `src/m6803.c`: the 6801 instruction set, the on-chip registers and 128 bytes of RAM, interrupts, WAI, MUL), the plain MC6847 reading the board's own RAM addresses (`PT_6847_MC10`), the 74LS155, 74LS367, 74LS76, MC14503 and the 2564 ROM, with the board's 74LS74 clock stretch and !WIN write window simulated chip by chip. It boots to the Microcolor BASIC `OK` prompt and takes the keyboard (capitals without Shift, Esc = BREAK; Shift plus a letter makes a semigraphics block on this ROM). Notes: the schematic has no layout, so the parts are placed where a top-view photo of the board shows them (the chips are all drawn pin 1 at the top left, and U12, U13 and U20 are matched to the photo by the silkscreen: a guess for U12, which is not visible); the schematic wires the 6803's A12 pin to net A11, which the converter patches. Put `mc10.rom` in `roms/mc10` (see the README). Not built: cassette, sound, the serial port and the expansion port.

- **Dragon 64 (Tano tab): first release.** `--machine dragon64` or `--board dragon64`, or the new Tano tab. Built at pin level from the issue 6 board, whose netlist comes from the KiCad PCB of the Dragon schematics project (through `tools/kicad_pcb2c.py`). It reuses the CoCo 2's 6809E, PIAs and 4164s, and adds the 6883 SAM (with the VCLK output), the plain 6847 (it counts its own CLK pin, and reads the RAM's byte from the 74LS273 latch the board puts between the RAM and the video chip), the 6551 ACIA, a real 74LS74, 74LS273, 74LS393 and 74LS390. The PAL timing circuit of the board (the counters and gates that stop the 6847's clock to stretch its 262 lines to the 312 of 50 Hz) is simulated chip by chip: the frame rate comes out at 50 Hz. It boots to the Dragon BASIC banner and takes the keyboard (the Dragon's matrix, found by pressing every crossing). This is the PAL board: the Tano Dragon was an NTSC Dragon 64, which is not drawn. Not built: the analog chips (sound, joysticks, the PAL colour encoder), cassette, serial port, printer, cartridge and the disk.

- **Color Computer 2 (Radio Shack tab): first release.** `--machine coco2` or `--board coco2`, or the new Radio Shack tab. Built at pin level from the 26-3134B/3136B board, whose netlist comes from the KiCad PCB of the coco_motherboards project through the new `tools/kicad_pcb2c.py` (it reads the pads and their nets straight from a PCB, which the schematic tracer could not do for a schematic of nested sheets; `tools/pcbparts.py` says which chip is which model). New chip models: a cycle accurate MC6809E core written for this simulator (`chips/m6809.h`, `src/m6809.c`: the whole instruction set with its real timings, interrupts, HALT, SYNC, CWAI), the 74LS785 (MC6883) SAM (the memory map, the E and Q clocks, /RAS /CAS /W and the multiplexed address of the two RAM accesses in each cycle, the video address counter with its X and Y dividers) and the MC6847T1 (it draws the picture from the bytes the SAM's counter makes the RAM give it, and is also the transceiver between the CPU's data bus and the RAM's). The PIAs are the 6520 of the PET, the RAM eight 4164s, the ROM the 27C128. It boots to the EXTENDED COLOR BASIC 1.1 prompt and takes the keyboard (the matrix is wired through the PIA's nets: capitals without Shift, Esc = BREAK, Home = CLEAR, Backspace or Left = left arrow, arrow keys). The 6847's character set and colours are from floooh's chips project (zlib licence, notice kept in `src/coco_chips.c`). Put the ROMs in `roms/coco2` (see the README). Not simulated yet: cassette, joysticks, sound, the serial port, cartridges, the disk controller, and the SAM's fast and address dependent speeds (the machine always runs at 0.89 MHz).

- **Apple IIe (Apple tab; replaces the Apple ][+).** `--machine apple2e` or `--board apple2e`, or the Apple tab. Built at pin level from the 050-0051-D schematic (redrawn in KiCad by baldengineer's "bit-preserve", CC BY 4.0), which `tools/apple2_sch2net.py` reads into a netlist and `tools/apple2e_netlist2c.py` turns into `src/apple2e_board_data.c` and the part table. The MMU and IOU are not on the schematic as logic, so their models are generated by `tools/vhdl2c.py` from frozen-signal's CC0 `Apple_IIe_MMU_IOU` VHDL (`tools/gen_apple2e_chips.sh`); the timing HAL is the original ABEL equations. The 6502B, 64K of 6664 DRAM, the four ROMs, the keyboard encoder and ROM, and the 14.31818 MHz clock and video all run at pin level. It boots the unenhanced ROMs to the `Apple ][` banner and `]` prompt and takes the keyboard. The purpose is to troubleshoot the board, not to load programs. Not simulated: slots and the 80-column card (the ROM's auxiliary RAM test therefore reports a mismatch), disk, cassette, paddles. The Apple ][+ is removed. Put the ROMs in `roms/apple2e` (see the README). UC1's 7M and 3.58M divider is wired as beeped out on the real board (the KiCad capture had two of its pins swapped), which gives the 16 clock long cycle and 912 clock lines.

- **Commodore 128: CP/M's screen is black, not magenta.** The VDC's answer to a Z80 read was on the bus only for the clock before the Z80 took it, so the Z80 read $FF (the pulled-up bus) instead of the register: the start-up ROM's read-modify-write of the VDC's R24 (`IN A,(C)`, `AND $7F`, `OUT (C),A`) wrote $7F and set its reverse-screen bit, which turned CP/M's black-on-light-purple text into purple text on a purple page. The VDC now keeps a Z80 read's data out until the Z80 has latched it; CP/M shows light purple text on black, as its attribute byte says.
- **Commodore 128: fast serial, and five fixes for CP/M, which now reaches the A> prompt.** The drive now answers the C128 Kernal's fast-serial handshake (8 sync pulses on SRQ before a command; a byte clocked on SRQ in each direction), so the Kernal marks the 1581 as fast, the CP/M BIOS stops treating it as a 1541 and uses fast sector reads. Found on the way: in Z80 mode a memory read of $D500-$D50B was also answered by the MMU registers (they answer the Z80's I/O only), which broke the BIOS read routine that straddles $D500; the CIA's read-to-clear interrupt register was cleared by the first clock of a Z80 I/O read and returned 0 on the next, losing the "byte received" flag; and a DRAM write strobe lingering into the next Z80 cycle wrote the byte again at the next cycle's address (it overwrote BIOS code during the CCP.COM load). And a read of $FF00 returned the RAM's byte ANDed with the MMU's CR (two outputs on the bus, the low bits win), so the BIOS's save-and-restore of the CR around its calls into the start-up ROM put the Z80 in bank 0, where the CCP's stack read back as ROM and the boot started over; the RAM now stays off the bus while the MMU answers there. CP/M Plus boots from the ZPM system disk to the `A>` prompt. `DIRECTORY` from BASIC still works.
- **The right column can be resized.** Drag its left edge (the pointer turns into a left-right arrow there) to make the Monitor, Controls and Oscilloscope column wider or narrower; the monitor picture scales with it. It stays between 340 pixels and the window width less 320 for the board.
- **TS1000/ZX81: a RAM option, 2K or 1K.** The ZX81 had 1K and the TS1000 has 2K on the same board. The new *RAM* drop-down (next to the board choice) leaves A10 of the RAM chip out for 1K, so the 1K repeats at $4400 as on a real 1K machine; the ROM's own memory test then finds RAMTOP at $4400 (1K) or $4800 (2K). The default stays 2K. The change restarts the machine.
- **The TS1000 is labelled TS1000/ZX81** in the Timex board drop-down, since it is the ZX81 circuit.
- **Commodore 128: a Z80 I/O instruction no longer writes the RAM under the chip.** The Z80 core lets /IORQ go while the I/O address is still on the bus, so the DRAM took the tail of every `OUT` as a memory write: the start-up ROM's VDC writes (`OUT (C),A` with BC=$D600/$D601) wrote over CP/M's BIOS code at $D600, which made CP/M ask for "Insert Disk L in Drive A" and stop. The DRAM now ignores a write while the Z80 is between an I/O cycle and its next bus cycle. CP/M gets past that prompt and on to reading the directory; the A> prompt is not reached yet ("BIOS Err on A: No CCP.COM file").
- **Commodore 128: CP/M stays up, and a Disk... button.** CP/M Plus now runs past the boot banner instead of starting over: the Z80 sees RAM at $D000-$DFFF whatever the CR says (it reaches the chips by I/O), and the start-up ROM covers only the bottom 4K of bank 0, so CP/M's page zero (the `CALL 5` entry) in bank 1 is RAM. A new *Disk...* button (C128 only) opens a file dialog to put a `.d64`, `.d71` or `.d81` in drive 8, *Eject* takes it out again, and a small red box next to it lights while the drive is busy.
- **Commodore 128: a disk drive on the serial bus.** The serial connector (CN6) now has a drive behind it: drop a `.d64`, `.d71` or `.d81` on the window, or give it on the command line, and `DIRECTORY`, `LOAD` and `RUN` work through the real IEC bus (ATN, CLK, DATA, SRQ), with the 1581 burst commands (fast serial on SRQ) too. A disk is write protected for now (no `SAVE`). The 1581 CP/M disk's boot sector redirect is understood, so `BOOT` runs the CP/M boot sector, which loads the Z80 loader by burst reads. Also fixed: the Z80 had no common RAM (the 8722's RCR applies to it too), and the 8502 read a stale byte on its first cycle after the Z80 had the bus. CP/M Plus boots from the ZPM system disk with `BOOT`, to the "CP/M 3.0 on the C128" banner on the 80-column screen. More fixes for that: the 8722 ignores memory writes at $D5xx from the Z80 unless I/O is switched in (its registers answer the Z80's I/O instructions), the VDC does one access per Z80 I/O cycle and its block fill/copy count is exact.
- **Commodore 128: C64 mode.** A new button, *Mode: C128 / C64*, starts the machine the way the real one does it: switched off and on with the C= key held, so the Z80's start-up code sets the 8722 MMU to C64 mode and the 8502 runs the C64 BASIC V2 and Kernal from the system ROM, with the 8721 PLA acting as the C64's. It boots to "**** COMMODORE 64 BASIC V2 ****", takes the keyboard and shows sprites. `GO64` from C128 BASIC works too, and a reset returns to C128 mode.
- **Commodore 128: the 80-column screen.** The 8563 VDC draws its RGBI picture (text with attributes, reverse, underline, blink, the cursor, bitmap mode, 8 pixel and double-wide dots) from its registers and 16K of video RAM, and a new button under RESET, *Monitor: composite / RGBI*, plugs the monitor into the VIC's or the VDC's output, as you would move the cable. The button also sets the 40/80 DISPLAY key to match and restarts the machine (the Kernal reads the key at start-up only), so one click gives the 80-column screen and another gives back the 40-column one; F11 still works on its own, followed by RESET. The monitor picture is now 784 x 544 (the 40-column picture twice as big). Not done: the VDC's smooth scrolling, interlace modes and light pen.
- **Commodore 128, schematic 310378 rev 7A (first release: 40-column C128 mode).** `--machine c128`, `--board 310378` or the Commodore tab. Built at pin level from the schematic: the Z80A starts the machine from the 4K start-up ROM and hands over to the 8502 through the 8722 MMU (MCR write, /Z80EN, /BUSRQ), with the U12/U13 latches and glue gates; 8721 PLA (from the read-out in `tools/8721-pla.v`, corrected against the raw chip dump: the VIC's character fetch in 128 mode, the colour RAM address and one Z80 I/O term), 128K of DRAM in sixteen 4164s, the 8564 VIC-IIe 40-column picture, two 6526 CIAs, the keyboard (C64 matrix plus the extra keypad columns read through the VIC; the keymap window shows it, Page Down is TAB) and both joysticks. The board view puts the chips and connectors where they are on the real board, taken from Johan Grip's C128 Neo / Open128 KiCad layout (CC BY-SA 4.0); the capacitors and resistors are placed automatically. It boots to "COMMODORE BASIC V7.0 122365 BYTES FREE" and takes the keyboard. Put the ROMs in `roms/c128`. Not simulated yet: CP/M, SID sound, the expansion port and the serial bus beyond the wiring. Netlist: `tools/c128_board.py`.
- **Commodore Plus/4, schematic 310164.** The Plus/4 (`--machine plus4`, `--board 310164`, or the Commodore tab), built on the C16's TED, 7501 and PLA models: 64K of DRAM in eight 4164s (U11-U18) behind the 74LS257 multiplexers, four ROMs (BASIC, KERNAL and the two 3-plus-1 function ROMs on F1), the 6551 ACIA (registers only), the user-port 6529B and the 74LS175 ROM latch with the 74LS139 and 74LS27 selects. The netlist was typed from the schematic and the service manual (`tools/plus4_board.py`); placement is approximate. It boots to "COMMODORE BASIC V3.5 60671 BYTES FREE", takes the keyboard (same map as the C16, shown in the keymap window), both joysticks (CN5, CN6 with the diodes CR11-CR20) read correctly through JOY(), and F1 starts the 3-PLUS-1 ROM. Put the ROMs in `roms/plus4`. Sound, analog video and double clock speed are not simulated; the cassette and serial bus are wired but untested.
- **Fixed:** the 74LS175 model had Q4 and /Q4 (pins 15 and 14) swapped. The TED now treats $FC00-$FCFF as RAM when the ROMs are switched off (BASIC keeps strings there); this does not change the C16 boot (12277 bytes free).
- **Commodore 16, ASSY 250443 (PCB 251789, schematic 251788).** The C16 (`--machine c16`, `--board 251788`, or the Commodore tab): the 7501 CPU, the 7360 TED (a new model: it makes the system clock from the 14.31818 MHz crystal, the DRAM strobes /RAS, MUX and /CAS, the ROM selects /CS0 and /CS1, AEC and BA, does the character DMA and the refresh, and draws the 40 x 25 text, extended colour, multicolour and bitmap screens; its timers, raster interrupt, keyboard latch ($FF08) and the ROM on/off switch ($FF3E, $FF3F) work; the sound, the analog video outputs, the light pen and the double clock speed are not simulated), the 7700-010 PLA (from its truth table), the 6529B keyboard port, the 74LS175 ROM latch, two 4416s behind the 74LS257 address multiplexers, and the two 23128 ROMs. The netlist was typed from the three sheets of the schematic and the service manual (`tools/c16_board.py`); the chips and connectors are placed as in a photo of the board, the passives near their chips. It boots to "COMMODORE BASIC V3.5 12277 BYTES FREE" and takes the keyboard (Esc = RUN/STOP, Insert = ESC, Tab = CTRL, Left Alt = C=, F4 = HELP); programs (`.prg`, BASIC at $1001) load and RUN. The ROMs are not included: put `basic.318006-01.bin` and `kernal.318005-04.bin` in `roms/c16`. The two joysticks work (the keypad 8 2 4 6 and 0 for fire is port 1; PgUp, PgDn, Del, End and Right Ctrl is port 2; the select lines, the diodes D1-D10 and the EMI filters are simulated, and BASIC's JOY() reads them); the keyboard map window shows the C16's keys. The cassette and the serial bus are wired but have nothing to talk to.
- **The Spectrum 48K ROM is a file too.** `chips/zx48-rom.h` is gone: the 16K ROM (the image of IC5, SHA-1 5ea7c2b824672e914525d1d5c419d71b84a426a2) is read from `roms/zx48` (any 16K .rom or .bin there), or from `roms` or the current folder when the name has zx48, 48k or spectrum in it. A missing ROM shows in the status line. **Put the ROM in `roms/zx48` after pulling, or the Spectrum boards will not start.**
- **The C64 ROMs are files, like the VIC-20's and the PET's.** The BASIC, KERNAL and character ROM images are no longer compiled into the program (`chips/c64-roms.h` is gone): they are read from `roms/c64` (or `roms`, or the folder you start from) at start: BASIC 901226-01, KERNAL 901227-03 and characters 901225-01, or for the 250469 the 16K BASIC + KERNAL image 251913-01. A missing ROM shows in the status line. **If you build from a checkout, put your ROM files in `roms/c64` or the C64 will not start.** The images are Commodore's and are not in the repository any more.
- **VIC-20 key map.** The keyboard map window (the C64's layout, with its PC keys: Tab = CTRL, Left Alt = C=, Esc = RUN/STOP, Page Up = RESTORE) now also opens on both VIC-20 boards; the host keys follow it.
- **Commodore VIC-20, ASSY 250403.** The cost reduced VIC-20 board (`--board 250403`, `--machine vic20b`, or the Commodore tab): 6502, two 6522s, the 6560 (a new model: it divides the 14.31818 MHz crystal, drives the video bus in phase 1, fetches the matrix, colour RAM and characters and draws the 22 x 23 screen, registers $9000-$900F; sound, the analog video outputs, paddles and light pen are not simulated), 2114s and 6116s, the three 74LS138 decoders, the 74LS245 bus switches and the 7406. The netlist and the layout come from jimbro1000's KiCad project of the 250403 (the "Vicky Twenty" replica), with two fixes found by booting it: the 6502 address line A11 and the block select BLK4 were one net, and both 6522s were selected by A4. The ROMs are not included: put the BASIC (901486-01), KERNAL (901486-04) and character (901460-03) images in `roms/vic20`; a KERNAL dump one byte short (8191 bytes) is padded with $FF. It boots to the READY screen and takes the keyboard (Esc = RUN/STOP, Page Up = RESTORE). 
- **Commodore VIC-20, the early board (324001, MDK 25HB).** The VIC-20 with eleven 2114s (`--board 324001`, `--machine vic20a`): the colour RAM UE1 and five pairs UD2/UE2 ($0000), UD3/UE3 ... UD6/UE6 ($1000-$1FFF) on the outputs 0 and 4-7 of the 74LS138 UC4 (schematic 324001 sheet c). The circuit is the 250403's with that memory, plus the glue logic read from sheets a and c (`tools/vic20a_from_b.py`): the crystal oscillator and cross-coupled phase latch on the 7402 UB9, and the pin allocation of the 74LS02 UC3, 74LS04 UC2 and 7406 UB4, which differ from the 250403's. The rest of sheets a and b (VIAs, decoders, 6502) agree with the 250403 where I checked; the passives keep the 250403's references and values. The chips and connectors are placed as in the photo of the 25HB board; the passives are put next to the chip they connect to, not where the photo has them. Boots to the READY screen like the 250403.
- **A Commodore tab.** The C64 and the PET are one tab, Commodore, with the machine (PET 4032, PET 8032, C64 250407, 250425, 250469) in the drop-down; the tabs are now Commodore, Spectrum and Timex.
- **The .exe's icon with `make`.** `mingw32-make` now embeds the icon (src/icon.rc, src/c64-hw-sim.ico) as `build.bat` does; before, only `build.bat` did.
- **Chip types on the chips.** On every machine the logic, buffer, clock and glue chips are now named by their type (74LS00, 74LS157,
  74LS244, 4066, 556, 8701, 7406...) instead of a function word (GLUE, MUX, BUF, NAND, SW, INV...); the function is in the lines under
  the name when you zoom in. CPUs, VIC/SID/CIAs, ROMs and RAMs keep their names (CPU, VIC, BASIC, RAM1...).

- **C64 ASSY 250425.** A third C64 board (`--board 250425`, `--machine c64b`, or the board drop-down): the 250407 with the clock PLL
  (U29, U30, U32, the 74LS629 and the loop parts) replaced by the 8701 clock generator at U31, from schematic 251469. Generated from the
  250407 tables by `tools/c64_250425_from_250407.py`; netlist checked against the schematic (U27 gates, crystal trimmer, R31 differ from the 250407); layout is the 250407's with the PLA, SID, VIC, 8701, Y1, CT1 and C58 placed from a photo of a 250425.

- **PET chiclet keyboard.** The 4032 has a `keyboard` option (`--option keyboard=graphics|chiclet`, or the control panel): the 2001's chiclet
  keyboard, from a photo. It has the graphics keyboard's matrix, so only the Keyboard window changes (key places and legends, RETURN two
  rows tall); typing works as before.

- **TS1500 placement.** The TS1500's parts are placed from a photo of the board; the buck regulator and wires on it are mods and are not drawn.

- **Sinclair ZX80.** A seventh machine (`--machine zx80`, Timex in the control panel): Z80A and discrete TTL (no ULA), 2 x 2114
  (1K), the character latch, address multiplexers, line counter, video shift register and sync logic, from the ZX80 circuit
  diagram (netlist read from the vector PDF, `tools/zx80-extract/`). Two ROMs: the ZX80's own 4K (`roms/zx80/`) or the ZX81's 8K
  (`roms/ts1000/`), chosen with `--option rom=zx80|zx81` or the ROM button (the ZX81 ROM runs in FAST mode: no NMI generator).
  Parts placed from a scan of an Issue 3 board (resistor groups in order, not read from the silkscreen).
  Its keyboard is the ZX80's own (same matrix as the ZX81, different shifted keys: NOT AND THEN TO, HOME, EDIT on SHIFT+NEWLINE, " $ ( ) * on SHIFT+Y U I O P), also in the Keyboard window; `--option keyboard=zx81` (or the control panel) switches to the ZX81's keys.
- **Timex Sinclair 1500.** A sixth machine (`--machine ts1500`, Timex in the control panel): Z80A, the 68 pin gate array U5
  (the ZX81 ULA's logic, reused from `src/ula81.c`, plus its own DRAM timing), 8K ROM, eight 4116 DRAMs (16K), the
  74LS244/245 buffers, keyboard diodes and edge connector. Boots to the K cursor headless and runs `PRINT 1`. The netlist
  is transcribed from the schematic "TS-1500 Rev 1.0, redrawn 2015" (Dick Berry), which prints every pin of U5; ten of
  them (the Z80 control lines) were also checked by continuity on a real board and agree. The refs are the real ones (Z80
  U7, keyboard J5 / J6, diodes D10-D17, R25 and R28 in the ROM lines, U6 DIR on /WR). The video, MIC and EAR corner is
  transcribed (passives only). The ROM is not shipped: put it in `roms/ts1500`. The Keyboard window shows the TS1000 keys.

- **Timex Sinclair 1000 (ZX81), Issue 3.** A fifth machine (`--machine ts1000`, Timex in the control panel): Z80A,
  ULA (a functional model, `src/ula81.c`), 8K ROM, 2K RAM, the buffer resistors, the /WAIT and clock transistors,
  keyboard diodes and the edge connector. Boots to the K cursor headless and runs `PRINT 1`. The netlist is
  transcribed from the schematic SRC 049 (re-drawn by Ron Reuter); what the schematic doesn't say (the order of the
  R35-R47 pull-ups, the keyboard and modulator connector pins) is marked INFERRED in `tools/ts1000-netlist-src/sheet01.py`.
  Placement is from a scan of an Issue 3 board. The 8K ROM is not shipped: put it in `roms/ts1000`.
  The Keyboard window has the ZX81 keys (RUBOUT is the same as DELETE).
- **Keyboard map.** A Keyboard button in the controls opens a window with the machine's keys and the
  PC key that types each one (`src/keymap_view.c`): the Spectrum and TS2068 (keywords, SYMBOL SHIFT
  legends), the C64 (physical layout), the PET 4032 and 8032 (the editor ROM's key table, in scan order).
- **Timex Sinclair TS2068.** The TS2068 PC board 335-850001-03 as a fourth machine
  (`--machine ts2068`, TS2068 in the control panel): Z80A, home ROM and EXROM, 4416 DRAMs,
  AY-3-8912, keyboard and joystick diodes, dock connector, and a model of the SCLD with
  its display fetch and contended clock. Boots to the BASIC screen headless; netlist
  from the Technical Manual schematic, placement from its layout drawing. The SCLD
  timing is assumed. No tape, file loading or sound yet; a 03D board's patch board is not
  modelled. Written by Claude, directed by David Green (daver99999). See `docs/TS2068.md`.
  The ROMs are not included.
- The program is now built as `8BitHWSimulator` (`8BitHWSimulator.exe`).
- **Commodore PET.** The 8032080 universal dynamic board, as a 4032 (40
  columns, graphics keyboard) and an 8032 (80 columns, business keyboard), both
  in the same program: pick PET in the control panel, then the board (`--board
  8032080-40` or `8032080-80`). Pin level models of the 6520, 6522 and 6545 (new
  cores, `chips/m6520.h`, `m6522.h`, `m6545.h`, with unit tests in
  `tests/chips/`), the 4116 and 2114 RAMs, the ROM sockets, the glue logic and the
  power section, with the chips where they sit on the real board. Programs
  (`.prg`, `.pet`) load and run; ROMs are found in `roms/pet` by part number or
  opened from the file browser; RESET button. Netlist transcribed from Commodore's
  logic diagram 8032081 rev E (`tools/pet-netlist-src/`, rebuilt by
  `tools/pet_netlist2c.py`), placement read from the assembly drawing 8032080 rev
  J. Written by Claude, directed and tested by David Green (daver99999). See
  `docs/PET.md`. The PET ROMs are not included.
- The fault atlas and the diagnosis tools do not cover the PET; the Diagnose
  section says so instead of failing.
- `board_part_info` and the other part accessors cope with a part that has no
  description (a chip with none used to crash the board drawing).
- The Makefile links `winmm` on Windows (`timeBeginPeriod`), as build.bat already did.
- Builds with any MinGW toolchain again (MSYS2, TDM-GCC, older mingw-w64),
  not just w64devkit: win_perf.h now looks up its Windows 10 power and
  CPU-set functions at run time instead of needing headers that declare
  them ("implicit declaration of function 'SetThreadInformation'").
  The .exe also starts on Windows 7/8 again, where those calls are skipped.

## V1.3 (2026-11-11)

- Continuity: the readout names what drives the net tested, from what
  each pin drove this frame ("Driven by U7.40"), and triangles on the
  yellow wires point the way the signal goes. A net several chips drive
  (a bus, open collector lines) names them; "Nothing drives it" (orange)
  is a net with inputs and no output driving it: a dead chip or an open
  leg.
- Pin colors: -5V and +12V get their own colors (to a logic probe they
  read low and high, like GND and +5V), and high is a true red.
- A fault on the board is outlined in white (no pin color is white),
  not red or orange.
- The drop-down lists with a tooltip open on the first click: the
  tooltip is drawn after the list now.
- The test ROM, version 7 (not yet run on the bench): result 12, the
  Spectrum's own ROM. A routine copied to the lower RAM writes 20 to
  port 1F, the ZX Diagnostics paging port the SteamCard Pro decodes
  too, which releases /ROMCS. It takes the CRC of 0000-3F7F and pages
  the cartridge back in; a good 48K ROM gives E295. The diagnosis tells
  apart a cartridge that didn't page out (the CRC is the test ROM's own)
  from a bad ROM. Result 11 also writes 18 to port FF: EAR must not
  change, as the ULA only answers ports with A0 low. Twelve captures
  now; version 6's image is kept (carts/zxtest-v6.rom). The simulated
  cartridge pages out the same way: a write to ports 00-1F with bit 5
  set, and /RESET pages it back in.
- The SteamCard Pro's I/O, traced on the card (v1.2): an LS138 on
  /IORQ, /WR and A5-A7 (writes only). Ports 00-1F are paging, 20-3F the
  data LEDs, and nothing is on E0-FF. The bank is set by the DIP switch
  only.
- Diagnose by probing: Save... and Load... The readings, the settings
  that rank them (the screen, the strategy, legs or pads, chip markings,
  the repair records' weights) and a report of the suspects, as a text
  file to read, send, or load again. --probe-load FILE prints the same
  report without the window, with the weights it was saved with.
- Diagnose by probing: Import capture... froze the program (its file
  dialog was opened while the window was being drawn, with the board
  locked). Its dialogs now open after the frame, like the others.
- Diagnose by probing, tidied: the reading buttons are filled in the
  board view's colours (low blue, high red, pulsing yellow, floating
  grey, bad levels magenta) and sit on one row; "Same as a healthy
  board" says, and is coloured as, the reading it enters. Less repeated
  text: where to probe is said only when it isn't what "Probing on"
  says, the suspects' split and the capacitor warning's reasons are
  tooltips, the start text goes once there are readings, the pin entry
  is one row, the file buttons one row. Each cause: its name and a
  normal-height Apply & Inspect button, the description under them; the
  healthy board no longer shows the test script's description.
- tests/probe-file.sh: a file saved by the window's Save... read back by
  --probe-load must give the report it holds; the files Load must refuse.
- The test ROM, version 5: each RAM bank's address lines (results 9 and
  10, after the bank's data walk: the upper bank now has one too) and
  the EAR input's level after OUT 00/08/10/18 (result 11). The
  diagnosis names, from the board's own wiring, the multiplexer output
  (both of a DRAM pin's lines wrong), the multiplexer input (one), the
  multiplexer itself (several of its outputs), or one chip's address pin
  (one or two data bits); the march's failure in the same bits then
  points back to it. Eleven captures now (results in the ROM's order);
  version 4's image is kept (carts/zxtest-v4.rom) and its captures are
  read as before. tests/la-zxtest.sh: two more faults (IC3.2 open,
  IC25.7 to GND).
- The test ROM, version 6: test 2 checks a CRC-16 (CCITT-FALSE) of the
  cartridge's bytes instead of a sum, so bytes read swapped or from the
  wrong address no longer cancel out. The screen says ROM CRC. Version 5's
  image is kept (carts/zxtest-v5.rom).
- The EAR input on the Issue 1 and 2: MIC alone (OUT 08) reads as EAR, as
  a real Issue 2 does (0 1 1 1 after OUT 00/08/10/18; the Issue 3 on reads
  0 0 1 1). The test ROM's diagnosis judges result 11 by the board's
  issue: other values name the resistors around the ULA's SOUND pin, or
  a wrongly set issue.
- The test ROM's diagnosis: result 11 is printed under its own heading
  (it comes in the upper RAM's capture); a folder of older captures
  counts its own number of captures; on an Issue 6A the ZX8401's input
  pins are named (not the 74LS157's); "the CPU drives it right" only
  when test 1 passed; IN FE reading FF both times is "nothing answered
  the port read", not the EAR circuit; with the contention wrong, the
  lower RAM's address lines aren't listed pin by pin (the contention
  explains them).
- tests/la-zxtest.sh: a real Issue 2's v5 captures, the same read as an
  Issue 3B (its EAR values aren't a 3B's), a healthy Issue 3B; three
  duplicate cases dropped (IC8/IC13 data0=0, IC2.16 to GND).
- zxtest/zx-diagnostics-crosscheck.md: what ZX Diagnostics tests on a 48K
  compared with our test ROM, and what to add (the floating bus, the
  ULA's port decoding).
- A test ROM for 16K/48K Spectrums, made for the logic analyser
  (zxtest/, built with sjasmplus): nine tests in a loop (data and address
  lines, the ROM's sum, a march over the lower and upper RAM, the ULA's
  ports, the interrupts, contention, the upper RAM's refresh), each
  writing its result to an address in the ROM area the analyser triggers
  on, and the results on the screen. Version 3: the refresh test (the
  upper RAM filled, read back after 1.6 s untouched); the border yellow,
  not green, when no upper RAM answers (right on a 16K only), with the
  two bytes read back in the result (FF FF: nothing there; else the stuck
  chips are named); the ALIVE line shows the version (it showed 0000).
  Version 4: a table of its constants at 00A0 (addresses, the frame
  counts, the version), read by the diagnosis instead of copies in the C
  code. Captures of an older version are compared with that version's
  image when it is kept (carts/zxtest-v3.rom). Unlike the ROM's own RAM test it holds a 1 in every bit: a
  simulated weak IC22 (D7) passes all six boot stages and fails it. Run
  on a real Issue 2 from a SteamCard Pro cartridge: every result the same
  as the simulated board's. zxtest/zxbench.rom: the cartridge's bench
  check.
- --la-record plugs a ROM image named on the command line into the
  simulated board.
- The test ROM's diagnosis: --la-diagnose DIR --la-zxtest, and in the
  logic analyser window "It runs: the test ROM (a cartridge)". No reset:
  eight captures in about 30 s, each test's result put into parts (the
  RAM chip of each bad bit, the bank as a whole, /INT held low, the ULA's
  contention first when it breaks the lower RAM too). tests/la-zxtest.sh
  checks it on real captures and 18 simulated faults.

## V1.2 (2026-11-08)

- Logic analyser diagnosis, each thing said once: a dead board's idle
  stage says "it isn't running", and the summary why the boot's stages
  weren't taken (it said both twice). A board that passes says so in one
  line; the window keeps what the boot doesn't test (the same at every
  pass) behind **More**. The window leaves out the ROM routine's address
  in a stage's heading ("11E2") and "P-RAMT"; the terminal and
  diagnosis.txt keep them.
- tests/la-score.py says how many verdicts name the real fault in their
  first item, from the faults known: each simulated fault inside a chip,
  and the real folders listed in tests/la-faults.txt (four so far, from
  the records). The regression prints the score at the end. Now: 23 of
  26 in the first item, 2 right passes, 1 missed (IC22, which the ROM's
  own RAM test can't see). Each rule in the verdict notes which board it
  came from.

- "Diagnose by probing", on a Spectrum: **Import capture...** takes a
  logic analyser capture's lines (best idle.lac) as readings, low, high
  or pulsing; the analyser's "low" also fits floating (it reads 1.2 V
  low). `--probe-capture FILE --board B` on the command line. On the two
  dead Issue 1 captures the CPU is the only fault left; working boards
  fit the healthy board.
- The check of the verdict's parts tries what goes wrong inside a chip
  (an address line) before its pins, and gives the first item's parts
  two tries a turn: simulated IC6 addr2 is now found exactly. The
  regression has two check cases.

- The check against the captures works without a screenshot: after a
  fault, **Check the named parts' faults against the captures** (or
  `--la-check` with no `--la-screen`) puts the atlas's faults of the
  parts the verdict names on the simulated board (each part removed
  first, then its data bits, then the rest) and compares every stage.
  On simulated RAM faults it finds the right chip (IC8 data 0: exactly,
  6 of 6 stages).
- The "CPU isn't running" count says the lines are still (never
  changing, or only a few times), not that they never change.

- The build has no warnings left. Typing a path too long for the file
  browser says so, instead of opening a cut-off path. The logic
  analyser's allocations are checked: out of memory, it says so and stops.

- The regression (tests/la-diagnose.sh) replays each real capture folder
  as the board it was taken from, read from its diagnosis.txt (Issue 1,
  2, 3B, 4B, 6A, and RAM 16K), not always as an Issue 2. Four Issue 3B
  folders now say Issue 3B; nothing else changed.
- src/lacap.c (4,000 lines) is split by job into lacap.c (output,
  options, command line), lacap_file.c, lacap_record.c,
  lacap_compare.c, lacap_capture.c, lacap_rules.c, lacap_verdict.c and
  lacap_diagnose.c, sharing lacap_int.h. No change in what it does: the
  regression gives the same 73 verdicts.

- Logic analyser window, after a run: what it found comes first, under
  the stage boxes, and the run stage by stage below it. The captures'
  folder is a short name with an **Open folder** button. The stages are
  called as the boxes call them (RAM test, not ramcheck), "about 110 T"
  is "about 110 clock cycles", and "(cycle 57)" is "after 57 bus
  cycles". Skipped stage boxes are plain, without the strike-through.
  The window keeps the width you drag it to.
- While the logic analyser window is open, the Monitor shows the real
  Spectrum's screenshot (or says none was given), not the simulated
  board's healthy screen, which could be taken for the real one.

- Diagnose from screenshot: vertical bars are matched by how wide they are
  and how far apart, not where they start or which color comes first
  (both vary from board to board), and jailbars (the faint lines most
  Spectrums' video puts on the picture) no longer break them up. The
  screen of a CPU that never ran ignores the border (nothing set it: a
  real one's changes at every switch on). A real dead Issue 1's 2 white
  and 2 black bars went from "32 bars, 2 pixels wide" (63%) to the same
  bars (81%), all its causes the Z80. The analyser's verdict says what
  the screenshot shows first, then the nearest simulated screen, and
  calls a match under 80% rough. The matcher's own test is unchanged
  (60 screens: 36 first, 51 in the top 3).
- Logic analyser diagnosis: a CPU whose outputs are dead or floating
  (every address line low, /BUSACK low with /BUSRQ high) is named first,
  before the clock: a real Issue 1 read so (its address lines at 1.2 V,
  its clock there at the CPU) and was told "No clock".
- Logic analyser window: the results text is laid out as paragraphs. It
  was wrapped twice (for a terminal, then for the window), which broke
  sentences into fragments, and only an item's first line was colored.

- Logic analyser diagnosis: no more "it's in the folder from before: use
  it?" at every stage. A run always captures afresh (the folder's earlier
  captures go first). In the window it works in `last-diagnosis`, and
  **Save as** keeps a run in a folder of your choosing; its questions now
  say Continue and No (not "press Enter", "type n"). `diagnose.bat` asks
  before it replaces a board's earlier diagnosis.
- The logic analyser window is easier to follow at the bench: a row of
  stage boxes (blue now, green OK, red wrong, click for the stage's
  text); a big red ARMED with "LET GO OF RESET" while it waits for the
  Spectrum, TRIGGERED once captured; green Start and Continue, red Stop.
  The setup is hidden during a run, and **New diagnosis** clears the
  results and the outlines on the board.
- Logic analyser diagnosis: the frame interrupt's verdict names the ULA's
  pin through its resistor ("IC1 pin 12, through R26" on the Issue 1
  and 2, and R26 open as a cause). A 16K Issue 1 no longer fails the RAM
  test's end: its reads of 8000 (no RAM there, as on a working one) aren't
  a fault. Checked, simulated, on the Issue 1, 3B, 4B and 6A.
- The logic analyser window no longer outlines diode D7 when the verdict
  names a RAM chip's "bit D7" (a data bit after "bit", "bits", "line" or
  "pins" isn't a part on the board).
- README: the title is the repository's name; pictures of the analyser
  window (ARMED, TRIGGERED, a real IC13 verdict) and the outlined board.
- Logic analyser diagnosis with the screen: a screenshot of the monitor
  (Choose, Paste, drop, or **Pick a type...** from the simulated faults'
  screens when there's no capture card) is matched against the fault
  atlas with what the bus showed: whether it agrees with the bus's
  suspect, or, when the bus finds nothing, its own suspects (a bad ULA's
  video side). Given after a run it's matched at once; it's kept with the
  captures (`screen.png`). `--la-screen PICTURE` on the command line.
- **Check the screen's faults against the captures** (`--la-check`): each
  of the screen's faults put on the simulated board and every stage
  compared with what the analyser took, against a working board's. On a
  real faulty IC13, IC13's faults came first (5 of 6 stages the same, a
  working board 2). A minute or two on half the processors.
- Simulated boards can be recorded on several threads at once (the step
  hook is the board's own, not one for the program).
- Logic analyser diagnosis: working boards no longer fail the reset
  stage. /RESET rises slowly, so the analyser can see it low all through
  while the CPU runs: it now counts as held only when the CPU is still
  (before, "/RESET is low all through, the CPU never starts", and a
  needless "hold it, once more"). The reset button's bounce (the CPU
  starting again from 0000, up to 140 times) is skipped: the stage is
  compared from the last restart.
- The logic analyser window remembers which board is the master by its
  USB serial number (`la-boards.txt` beside the program), so another PC's
  COM numbers don't matter: **Find boards** shows the master and the
  slave, a **Swap** button, and whether the order is remembered or a
  guess. The wrong way round, a working Spectrum read as a dead one.
  `--la-diagnose` without `--la-ports` uses the remembered order.
- Logic analyser diagnosis: the boards the wrong way round are said so
  (CLK stopped with /WAIT and /BUSRQ both held low), not taken for a dead
  Spectrum. A /RESET that the analyser sees rise only after the CPU has
  been running no longer marks where the CPU started (it made a working
  part of the RAM test look like A8 and A12 stuck). A reset capture that
  begins just after the fetch at 0000 is lined up on its first cycle.
- Logic analyser diagnosis: a board that passes all six stages is no
  longer said to have "all of the RAM good". The ROM's own RAM test only
  writes 02, 01 and 00, so bits D2-D7 never hold a 1: a real Issue 3B
  with a faulty IC22 (upper RAM, D7) booted and passed, while ZX
  Diagnostics failed it. The verdict says so and points to a full RAM
  test.
- Logic analyser diagnosis: CLK reading stuck at the edge connector while
  the CPU runs the ROM's code now names the ULA's weak clock output (a
  real Issue 2: 1.4 V there, a new ULA fixed it), not "no clock". Left
  running, an address line that never changes while the ROM runs is a
  note, not a stuck line; the stack found in the ROM (the RAM test failed
  at its start) is named.
- Logic analyser diagnosis: the board's options (Controls: RAM 16K, chips
  fitted) are used for the working board it compares with, in the window
  and with --option on the command line. A 16K board used to fail at the
  upper RAM, compared with a 48K one. The header says "(RAM 16K)".
- Logic analyser captures of the Spectrum's edge connector (work in
  progress, before the real analyser was built): read a `.lac` or CSV file
  from the LogicAnalyzer program (`--la-info`), record the simulated board
  as the analyser would (`--la-record`), and compare a capture with the
  simulated board bus cycle by bus cycle from reset (`--la-compare`). See
  README, "Diagnosing with a logic analyser".
- Logic analyser: capture from the analyser itself over USB, without the
  LogicAnalyzer program (`--la-devices`, `--la-capture`; Windows and
  Linux). The channel map is now the real one (Jim's video), checked on a
  real Issue 2 that matches the simulated one for every bus cycle.
- Logic analyser: capture at a stage of the boot (`--la-trigger reset`,
  `ramcheck`, `ramdone`, `copyright`, `main`, `interrupt`, `addr=XXXX`),
  re-armed when the trigger was only a glitch on the address lines; the
  simulated board is recorded at the same stage to compare with. The
  comparison now tells what the CPU does apart from the data it moves (RAM
  data differences alone are the machine's state, not a fault), checks that
  RAM reads give back what was written, and reports the RAM test's result
  (P-RAMT). `--la-timeline` lists the boot's milestones, `--la-log` keeps a
  copy of what's printed.
- Logic analyser in the window: **Diagnose** > **Diagnose with the logic
  analyser...** runs the diagnosis (the real Spectrum over the analyser, a
  folder of captures again, or the simulated board with a fault) with its
  questions as buttons, its text in the window, and the chips the verdict
  names outlined on the board. `--la-window` opens and starts it (tests,
  screenshots).
- Logic analyser: `tests/la-diagnose.sh` replays every diagnosis folder and
  a set of simulated faults, and shows what changed against
  `tests/la-diagnose-expected.txt` (`LA_JOBS=N` for fewer cores).
- Logic analyser, `--la-diagnose`, from two real faulty Z80s: a CPU that
  isn't running while the idle capture shows its clock, /RESET, /WAIT and
  /BUSRQ right is named itself (or its power), and /RD with /WR both low
  marks one that drives nothing; all the data lines wrong from the ROM and
  the RAM alike are one item (the CPU first). A stuck line lists every chip
  on it from the netlist (a real faulty 74LS157 held A9 high). /M1 and
  /RFSH, which nothing on a 48K uses, are only a note when stuck (a Z80
  with a dead /M1 runs a 48K), and the bus is decoded without a line of
  them that hardly changes. A line that changes a few times where a working
  one's changes thousands counts as stuck.
- Logic analyser, `--la-diagnose`: a first stage, idle, before any reset:
  the Spectrum left running, captured at once at 14 MHz and for 49 ms at
  2 MHz. It needs no reset, so it works when /RESET is broken: /RESET low
  or pulsing, no clock, /WAIT or /BUSRQ held, /INT held low, missing or
  wrong, the CPU halted or astray. When the CPU isn't running at all the
  boot's stages are skipped. Taken on a real working Issue 2 at the
  copyright screen: the same as the simulated one. A capture taken at once
  no longer starts with a fake fetch from 0000 (the master board zero-fills
  its samples before the trigger).
- Logic analyser, `--la-diagnose`, from real faulty CPUs, logic and RAM:
  an address line the ROM sees otherwise than the edge connector (its
  wrong reads are its own bytes from the address with that bit the other
  way: a weak or floating CPU output, found on a real faulty Z80's A11);
  a RAM bank's address line that doesn't get through (the RAM test finds
  the byte 2^k above the bank's start the same cell as the start), with
  its multiplexer; a RAM bit the CPU reads otherwise than the analyser
  (the RAM test's DEC writes back one less than what the CPU got: a slow
  chip); /RESET held low with the button let go (a CPU can short it). A
  capture that can't be taken after a stage was wrong now ends the
  captures, not the diagnosis.
- Logic analyser: a bus cycle's address is now the one held longest in
  the cycle, not the one at /MREQ's fall, which with some ULAs (their
  clock shaped differently) was still changing: a faulty-looking ROM and
  a stage that seemed to go astray on a real board were only that.
  `--la-diagnose` also tells a CPU clock the analyser can hardly see (its
  pulses too narrow, from the ULA) and one that stops later, and then
  gives the rest as what the bus shows on that clock.
- Logic analyser, `--la-diagnose`: the ULA's timing with the CPU
  (contention). When every wrong byte of the lower RAM was written or read
  while the ULA fetched the screen (placed from /INT in the capture), and
  the right ones weren't, it names the ULA first and the RAM chips of the
  bits that lose after it (a real faulty ULA lost D3, D4 and D6 this way).
  A RAM bank wrong as a whole now names the data resistors to the CPU too,
  not only the address multiplexers. `--la-all` takes the later stages
  after one that's wrong and adds what they show (diagnose.bat uses it).
  Also: a keyboard line or key read low, a port read with all five lines
  low (the ULA's), "taken while /RESET was held" (and once more), no clock
  and a CPU not running as one finding, and the RAM test's reads and
  writes at the byte it stopped on. A simulated ULA fault for testing it:
  `--fault IC1:nocontention`.
- Logic analyser: `--la-diagnose DIR` diagnoses a Spectrum. It captures the
  boot stage by stage (reset, RAM test, its end, the copyright message, the
  main loop, a frame interrupt; it asks for each reset), compares each with
  the simulated working board, stops at the first that's wrong and says
  what to look at: a stuck line (with the Z80's pin), a data line, the ROM,
  the RAM chip by its bit and bank (or what the bank's chips share), where
  the ROM's own RAM test stopped, a CPU that isn't running or has no clock.
  A stage that never comes: what the CPU was doing then instead.
  `--la-replay` runs it again on DIR's captures, `--la-simulate --fault`
  on a simulated faulty board (21 faults tested, each named right).
- Logic analyser: the zx firmware for the boards (`la-firmware`, a small
  change to gusmanb's, GPL-3): its trigger needs the address for 60 ns, so
  the glitches as the Spectrum's address lines change don't fire it (they
  faked the later boot stages' addresses on a real Issue 2), and a capture
  is sent as soon as it's done. `--la-bootsel` restarts a board to flash
  it, `--la-devices` says which firmware each has, `--la-at MS` captures a
  set time after the reset.
- Diagnose by probing: the bench procedure always starts with reset, then
  the clock, at the CPU (C64 and Spectrum), even after picking the screen.
  Before, it skipped them when the faults left all showed the same there.
- Diagnose by probing: a net reachable only at a connector (the Spectrum's
  keyboard rows, which are A8-A15 behind diodes) is suggested only when it
  tells clearly more than a chip's leg. Before, it won ties against the
  chip's leg, so the keyboard connector came up far too often.
- How likely each part is to fail now follows a repairer's experience on the
  Spectrum: TR4 (the DC-DC converter's switch) first, then the lower RAM,
  the upper RAM, the CPU, the ULA and the ROM alike, then the logic.
  Resistors, capacitors, diodes, links, coils and crystals hardly ever fail
  (on the C64 too). Before, the ULA ranked above the RAM and TR4 with the
  resistors.
- Diagnose from screenshot: pictures that match about as well are now put
  in order of how likely their causes are (a cause 10 times likelier is
  worth about 0.7 points), and each picture's causes are listed likeliest
  first. A real bad ULA no longer comes out as "resistor R17 shorted".
- Diagnose from screenshot (Spectrum): a picture caused by faults between
  the ULA and the lower RAM also names "ULA (inside)". The simulator has the
  ULA at its pins only and can't show a ULA failing inside, but such a ULA
  gives the same pictures.
- TR4 and TR5 (Spectrum DC-DC converter) can fail at either junction,
  shorted or open (no +12V and no -5V, like the transistor taken out), or
  weak: it tests good but fails under load, so the 4116s' supplies sag and
  their cells forget. In the part's menu and in the atlas (50 new runs).
- An "Electrolytic caps: original / replaced" choice in both diagnosis
  windows. With original capacitors they warn that worn ones make faults
  the simulator doesn't have, so the results may not be reliable.
- Diagnose from screenshot: the screenshot stays at the top of the window
  while the list of matches scrolls under it, so it can be compared with
  every match.
- Diagnose by probing: a fifth reading, "Bad levels", for a line that is
  active on a scope but never reaches a proper low or high (two chips
  driving it at once, a weak or dead output). It matches the nets where
  the simulation saw outputs fight, and against a healthy-looking net it
  counts as a reading off. Under each such reading the window lists the
  chips that drive that net, and those one resistor further, since the
  simulator can't make an output weak and the atlas rarely has the cause.
  Before, a fight counted as "floating".
- Diagnose by probing: "Same as a healthy board" enters whatever the
  simulated healthy board shows on that pin, for when the scope looks
  like the simulator's. Each reading button explains itself when pointed
  at: pulsing is any activity at all, even a rare pulse; floating is
  nothing driving the line.
- The README's probing figures measured again on today's atlas (140
  faults over the seven boards). "Bad levels" changes them by no more
  than chance: the probing code from before it gives the same.
- Diagnose from screenshot (Spectrum): a screen nothing ever wrote, as when
  the CPU never runs, is recognised by its kind: the three thirds of the
  screen alike, busy across and changing from one character row to the
  next. It is matched to the board's "CPU never ran" pictures, labelled
  "Screen never written". The real RAM's power-on pattern and the border
  are random, so the simulated picture never matched pixel for pixel: a
  real dead Z80 used to come out as ULA faults, and now comes first.
  Pictures of a bad ULA, whose bars run down the screen unbroken, are not
  affected.
- A healthy board sheet: pointing at a pin also says what a working board
  shows there ("healthy board: PULSING, 705 kHz, high 83%"), and "Healthy
  board sheet" (Diagnose section) opens every pin of every chip and
  connector of the board on the bench as a page to read or print: its
  net, what a logic probe shows, and for a pulsing pin how fast and how
  much of the time high. `--healthy-sheet DIR` writes the page of every
  board.
- Save files are signed with a key made on this PC. A file without this
  PC's signature (someone else's, one saved by an earlier version, or one
  changed since) loads only after a question, since one altered on
  purpose could make the simulator read or write where it shouldn't.
- Repair records: "Gaps in the simulator" diagnoses every record's
  screenshot again and lists the repairs whose faulty chips none of the
  best matches names: faults the simulator is missing. `--repair-gaps`
  prints the same.

## V1.1 (2026-10-30)

- Diagnose: a "Paste screenshot" button (and Ctrl+V) diagnoses the picture
  on the clipboard: a screenshot copied from the capture program, or a
  picture file copied in the file manager. No need to save it first.
- Diagnose by probing: probe on the chips' legs (top side) or on the solder
  side ("Probing on" in the window). On a lifted or unsoldered leg the
  probe shows the chip's side (what it drives, or floating for an input),
  which tells an open leg apart from a healthy board; the pad alone often
  can't. It can also ask for one leg when only that tells the faults left
  apart. Uses the atlas's new leg readings (LEGS), in the atlas that
  comes with this release.
- A link or part that isn't fitted now says why when clicked: which option
  in the controls fits it, or that the board has no link there.
- Diagnose from a screenshot: the screen's edge is found in unevenly lit
  pictures too (a phone photo, brighter in the middle), where the whole
  picture used to be taken for the screen. A blurred screen edge, half
  border color, is no longer taken for something drawn on the screen.
- The menu of a chip's pin is wide enough for its longest choices
  ("Output dead inside the chip, stuck high" was cut off).
- Chip view: an arrow inside each pin shows which way it goes (into the
  chip: an input, out of it: an output, a diamond: both ways; none for
  power and analog pins).
- Pins wrongly called outputs are fixed: on the 74LS629 oscillators (U31)
  the frequency, range, capacitor and OSCVCC pins, on the 556 timer (U20)
  the THR and CV pins, the 8701's crystal pins, the LM1889's analog pins
  and some unused (NC) pins. Analog pins now say "analog" when pointed at.
  The atlas build drops the faults this removes ("output dead" on those
  pins) when run with C64HW_ATLAS_PRUNE=1.
- The fault atlas is corrected: 316 Spectrum faults (Issues 3B, 2, 1 and
  4B) had screens from an older version of the simulator, so a screenshot
  or probe diagnosis could suggest the wrong fault for them: 274 open pins
  and 42 solder bridges, mostly on the address multiplexers IC3 and IC4.
  It also has the new leg readings for probing on the chips' legs.

## V1.0 (2026-10-29)

First release of this fork of antirez/c64-hw-simulator. New compared
with the original:

- Four more ZX Spectrum 48K boards beside the Issue 3B: Issues 1, 2, 4B
  and 6A (the 6A's ZX8401 simulated as the 74LS chips it replaced), 48K
  or 16K, with their ULA, ROM and RAM chip options
- The C64C's board, ASSY 250469, beside the breadbin's 250407; its Super
  PLA (251715-01) simulated as the chips it replaced
- A fault atlas: about 10,400 simulated faults over the seven boards,
  with the picture each gives and the logic probe readings
- Diagnose from a screenshot, and diagnose by probing (it asks for the
  pins that tell the suspects apart)
- Repair records, kept with their screenshots, that feed the diagnosis
- Save states to files, a continuity test, native file dialogs, a light
  theme (by Henry), a one-step Windows build (build.bat)
