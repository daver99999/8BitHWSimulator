# MTX500 fault tests (simulator behaviour, 300 frames from power-on)

Run with `MTX_FAULT="<part>:removed" tests/mtx500/machine.sh 300`. Parts are named by silkscreen grid cell (see MTX500_NETLIST_NOTES.md).
Observed on the simulator, NOT yet compared with the real board. The runner reads the screen text straight from the VDP model, so a
"Ready" below means the CPU got to the BASIC prompt; it does not prove a picture would reach the monitor.

| Fault | Part | What the simulator does |
|---|---|---|
| none | - | boots to the BASIC Ready prompt, takes keyboard input |
| Z80 removed | U10A | dead: PC stays at 0000 |
| OS/BASIC ROM removed | U9H | runs off into garbage (PC wanders in RAM/ROM space), no prompt |
| Assembler ROM removed | U8H | crashes early (PC 0011, SP 061B): the OS touches ROM B at start-up and reads floating bus |
| Memory latch removed | U5A | no prompt, PC runs away |
| PAL removed | U6A | no prompt, PC runs away (no /CEA, no RAM select) |
| 74LS27 removed | U7A | no prompt, screen full of garbage, PC runs away |
| One RAM chip removed | U5C (D0) | no prompt, PC in RAM, stack in the wrong place: bad bit D0 |
| CTC removed | U8A | still boots to Ready (the OS does not need the CTC to reach the prompt; no interrupts, so tape/sound timing and cursor flash would be wrong) |
| Keyboard drive latch removed | U3A | still boots to Ready; keys would not scan |
| VDP removed | U9F | still reaches Ready in the CPU, but there would be no video: the runner's text dump is not a monitor |

Not covered yet: stuck address/data lines (use `U1E.5:open` style specs), video RAM faults (the 4116 traffic is not modelled), sound, tape.
