/* mtx500.h - the Memotech MTX500 computer board 4000-04. The netlist is typed in from the service manual schematic (mtx500_board_data.c, by
 * tools/mtx500_netlist2c.py, docs/MTX500_NETLIST_NOTES.md). The Z80, Z80 CTC, TMS9929A, SN76489, the PAL and the ROMs are pin level models
 * in mtx500.c around the cores in chips/; the 74LS parts and the DRAMs are the simulator's own. */
#ifndef MTX500_H
#define MTX500_H
#include "board.h"
#include "chips_common.h"
#include "z80.h"
#include "kbd.h"

#define MTX_FREQ             4000000    /* one cycle = one period of the 4 MHz crystal */
#define MTX_STEPS_PER_CYCLE  2          /* half periods */
#define MTX_CYCLES_PER_FRAME 80000      /* 50 Hz */
#define MTX_SCREEN_W         320        /* 256 pixels and a 32 pixel border */
#define MTX_SCREEN_H         256        /* 192 lines and a 32 line border */

typedef struct mtx500 {
    board_t board;              /* first: a mtx500_t is a board_t */
    z80_t cpu;
    uint64_t cpu_pins;
    int p_cpu, p_ctc, p_vdp, p_sn, p_pal, p_rom, p_romb;
    int pin_clk, clk;
    bool in_reset;
    uint8_t xtal;               /* level of the 4 MHz crystal node (stands in for the oscillator gates around it) */
    int32_t cache_addr, cache_data;
    uint8_t rom[16384];         /* IC46: OS in the first 8K, BASIC in the second */
    uint8_t romb[8192];         /* IC45: ASSEM */
    bool rom_ok;
    kbd_t kbd;
    uint16_t key_matrix[10];    /* per sense line (KB0-KB9), the drive lines (DR0-DR7) that are pressed */
    int pin_dr[8], pin_kb[10];
    int pin_rstg;
    uint64_t reset_until;
} mtx500_t;

static inline mtx500_t *MTX(board_t *b) { return (mtx500_t *)b; }
extern const machine_t machine_mtx500;
static inline bool board_is_mtx500(const board_t *b) { return b->m == &machine_mtx500; }
#endif
