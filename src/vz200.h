/* vz200.h - the VTech Laser 200 / Dick Smith VZ200 (PAL) computer board. The netlist is traced from the redrawn KiCad schematic of
 * rweather/vz200-restoration (vz200_board_data.c, by tools/vz200_netlist2c.py). The Z80 and the 6847 are pin level models in vz200.c around
 * the cores in chips/ and coco_chips.c; the 74LS parts and the RAMs are the simulator's own. */
#ifndef VZ200_H
#define VZ200_H
#include "board.h"
#include "chips_common.h"
#include "z80.h"
#include "kbd.h"

#define VZ_FREQ             3579545     /* one cycle = one period of the crystal Y900 (the Z80 runs at the crystal rate) */
#define VZ_STEPS_PER_CYCLE  2           /* half periods */
#define VZ_CYCLES_PER_FRAME 71592       /* 50 Hz */

typedef struct vz200 {
    board_t board;              /* first: a vz200_t is a board_t */
    z80_t cpu;
    uint64_t cpu_pins;
    int p_cpu, p_vdg, p_osc, p_rom[2], p_ram, p_vram;
    int pin_clk, clk;
    bool in_reset;
    uint8_t xtal;               /* level of the crystal node (stands in for the oscillator gates around Y900) */
    int32_t cache_addr, cache_data;
    uint8_t rom[16384];         /* U9 the first 8K, U10 the second */
    bool rom_ok;
    kbd_t kbd;
    uint8_t key_matrix[8];      /* per row (KR0-KR7, driven by A0-A7), the columns (KD0-KD5) that are pressed */
    int pin_kr[8], pin_kd[6];
    int pin_rst;                /* the reset RC node (C25, R15, D900) at the 74LS04 U13 */
    uint64_t reset_until;
} vz200_t;

static inline vz200_t *VZ(board_t *b) { return (vz200_t *)b; }
extern const machine_t machine_vz200;
static inline bool board_is_vz200(const board_t *b) { return b->m == &machine_vz200; }
#endif
