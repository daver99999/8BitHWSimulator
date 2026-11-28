#!/bin/sh
# Builds the simulator's cores and boards without the UI and runs tests/mtx500/machine.c.  Usage: tests/mtx500/machine.sh [frames] [out.ppm]
cd "$(dirname "$0")/../.." || exit 1
OUT=${MTX_BUILD:-/tmp/mtxb}; mkdir -p "$OUT"
SRCS=$(make -pn 2>/dev/null | grep '^SIM_SRC' | head -1 | sed 's/^SIM_SRC *:*= *//')
for f in $SRCS tests/mtx500/machine.c; do
    o="$OUT/$(basename "$f" .c).o"
    if [ ! -f "$o" ] || [ "$f" -nt "$o" ] || [ -n "$(find src chips -newer "$o" -name '*.h' -o -newer "$o" -name '*.inc' 2>/dev/null | head -1)" ]; then
        cc -O1 -Wall -Wextra -Wno-unused-parameter -Isrc -Ichips -Ithird_party -DSOKOL_GLCORE -c "$f" -o "$o" || exit 1
    fi
done
cc $(for f in $SRCS tests/mtx500/machine.c; do echo "$OUT/$(basename "$f" .c).o"; done) -lm -o "$OUT/mtx_machine" || exit 1
"$OUT/mtx_machine" "$@"
