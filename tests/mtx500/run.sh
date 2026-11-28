#!/bin/sh
# Boots the MTX ROMs (roms/mtx500: os.rom, basic.rom, assem.rom) on the chip cores and prints the screen.  Usage: tests/mtx500/run.sh [seconds]
cd "$(dirname "$0")/../.." || exit 1
cc -O2 -Wall -Wextra -Wno-unused-parameter -Ichips -o /tmp/mtx500_boot tests/mtx500/boot.c || exit 1
/tmp/mtx500_boot "${1:-3}"
