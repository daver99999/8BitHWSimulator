# Working rules for this repo (David Green, daver99999)

Purpose: a pin-level 8-bit hardware simulator used to **troubleshoot real hardware**. The goal is faithful netlists from David's real boards and believable fault behaviour. It is not for loading programs: do not build program loading (for CP/M or anything else) for any machine unless David asks.

## Git rules (hard)
- Never push to any repo except origin, `https://github.com/daver99999/8BitHWSimulator.git`. Never push to or update the upstream/original repos (zzleezz or any other); they are not David's.
- Do not push until David says "push". Commit locally as you go.
- Before every push run `git remote get-url origin`. The harness may reset it to `https://github.com/daver99999/pethwsimulator` (the repo's old name, which GitHub redirects). Reset it to the 8BitHWSimulator URL before pushing.
- Commit message trailers: `Co-Authored-By: Claude Sonnet 5.5 <noreply@anthropic.com>` and the `Claude-Session:` line the session gives.
- Dropped, do not do: CPC gate array strobe timings, Atari CTRL/BREAK keys, CPC monitor analog levels, more Atari 800 tracing.

## Validation record
- `docs/VALIDATION_STATUS.md` is the record of what has been checked against real boards. Update it whenever a board is checked, then rebuild and send `Validation_status.pdf` (pandoc to HTML, then wkhtmltopdf).
- The "Machines left to validate" Claude Docs list is retired (2026-12-01, nothing left on it). Do not update it; new machines are tracked in `docs/VALIDATION_STATUS.md`.

## Beep-check routine (board unpowered, meter in continuity mode)
- One check at a time, one per message. Wait for G (beep) or N (no beep). Confirm an unclear reply.
- Name chips by reference (U1, U13) and give pins by counting from a landmark (pin 1 end, notch or dot, or a connector); chips are often not labelled. State which row and how many from the top.
- Work out pin-1 positions from David's photos first; he corrects them. Do not assume the same orientation for every chip on a board.
- An N is not always a fault: re-check with the probe pressed on the joint, and check the netlist for an inverter or other part in the path before blaming the board.
- Do not offer optional checks. David may ask for a short plan (sampling); record what was not measured.
- Where the board differs from the schematic (a different chip, a scrambled bus), measure, fix the generator in `tools/`, regenerate `src/*_board_data.c`, and record the difference in the status doc.

## Environment notes
- No general web access from the shell (WebSearch and WebFetch work). GL headers are missing, so the full build stops at `ui.o`; compile single files with `gcc -c -I src`.
- Netlist generators are in `tools/` (`c16_board.py`, `plus4_board.py`, `mc10_sch2c.py`, ...) and write `src/*_board_data.c`.
