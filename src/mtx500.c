/* mtx500.c - the Memotech MTX500 computer board 4000-04.
 *
 * HOW TIME MOVES
 * One simulator cycle is one period of the 4 MHz crystal, two steps (half periods) each. The oscillator (IC "9D", a 74S04 with XTAL1 in its
 * feedback) is not simulated as a circuit: the machine puts the crystal's level on the node it drives, and the 74S04's other gates buffer
 * it into CPUPHI (the Z80), CTCPHI (the CTC) and PHI (the sound chip and the expansion bus). The VDP has its own 10.6875 MHz crystal: its pixel
 * clock (half of that) is counted from the same time base. The 74LS193 (9E) divides CLKX by 13 for the CTC's CK13 input as on the board.
 *
 * WHAT IS MODELED: Z80A, Z80 CTC, TMS9929A with its eight 4116 video RAMs (real RAS/CAS cycles on the board's pins), SN76489A, the PAL (memory map), the two ROMs, the 74LS decoders and latches,
 * the eight 4164s and their address multiplexers (the RC delays of the RAS/CAS timing chain are one step each), the 74LS273 port latches,
 * the keyboard matrix. NOT modeled: the video RAM refresh and the data-in wiring of the 4116s (unresolved on the real board), the analog parts (PAL video board, tape, power supply, the sound's analog level), the DART and the expansion port's devices.
 * The PAL IC4's logic is the memory map of the MTX (as MEMU documents it) and its input wiring is inferred (docs/MTX500_NETLIST_NOTES.md):
 * the fuse map is in no document. The purpose is to troubleshoot the board, not to load programs. */
#include "mtx500.h"
#include "coco_chips.h"
extern const part_type_t PT_74LS374;                /* apple2e.c */
#include "sokol/sokol_app.h"
#include "z80ctc.h"
#include "tms9929.h"
#include "sn76489.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MTX_RES_STEPS 400000        /* 50 ms of the 4 MHz clock, in half periods */

/* ------------------------------------------------------------------------ */
/* Z80A (U10A)                                                               */
/* ------------------------------------------------------------------------ */

static const int cz_addr_pins[16] = { 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 1, 2, 3, 4, 5 };
static const int cz_data_pins[8] = { 14, 15, 12, 8, 7, 9, 10, 13 };
enum { Z_CLK = 6, Z_INT = 16, Z_NMI = 17, Z_HALT = 18, Z_MREQ = 19, Z_IORQ = 20, Z_RD = 21, Z_WR = 22,
       Z_BUSAK = 23, Z_WAIT = 24, Z_BUSRQ = 25, Z_RESET = 26, Z_M1 = 27, Z_RFSH = 28 };

static void cz_eval(sim_t *s, part_t *p) {
    mtx500_t *z = MTX(p->user);
    uint64_t pins = z->cpu_pins;
    bool aoe = (pins & Z80_AOE) != 0;
    part_drive_bus_cached(s, p, cz_addr_pins, 16, Z80_GET_ADDR(pins), aoe, &z->cache_addr);
    pin_out(s, p, Z_MREQ, aoe ? DRV_BIT(!(pins & Z80_MREQ)) : DRV_Z);
    pin_out(s, p, Z_IORQ, aoe ? DRV_BIT(!(pins & Z80_IORQ)) : DRV_Z);
    pin_out(s, p, Z_RD, aoe ? DRV_BIT(!(pins & Z80_RD)) : DRV_Z);
    pin_out(s, p, Z_WR, aoe ? DRV_BIT(!(pins & Z80_WR)) : DRV_Z);
    pin_out(s, p, Z_M1, DRV_BIT(!(pins & Z80_M1)));
    pin_out(s, p, Z_RFSH, DRV_BIT(!(pins & Z80_RFSH)));
    pin_out(s, p, Z_HALT, DRV_BIT(!(pins & Z80_HALT)));
    pin_out(s, p, Z_BUSAK, DRV_BIT(!(pins & Z80_BUSAK)));
    part_drive_bus_cached(s, p, cz_data_pins, 8, Z80_GET_DATA(pins), (pins & Z80_DOE) != 0, &z->cache_data);
}
static const part_type_t PT_MTX_Z80 = { "Z80A",
    "A11:O A12:O A13:O A14:O A15:O CLK:m D4:B D3:B D5:B D6:B VCC:P D2:B D7:B D0:B D1:B /INT:m /NMI:m "
    "/HALT:O /MREQ:O /IORQ:O /RD:O /WR:O /BUSAK:O /WAIT:m /BUSRQ:m /RESET:m /M1:O /RFSH:O GND:P A0:O "
    "A1:O A2:O A3:O A4:O A5:O A6:O A7:O A8:O A9:O A10:O", cz_eval, 0, 0, 0, TECH_NMOS };

static void cz_edge(board_t *b, int clk) {
    mtx500_t *z = MTX(b);
    sim_t *s = &b->sim;
    part_t *p = &s->parts[z->p_cpu];
    if (p->dead) return;
    uint64_t pins = clk ? Z80_CLK : 0;
    Z80_SET_DATA(pins, (uint64_t)part_read_bus(s, p, cz_data_pins, 8));
    if (!pin_in(s, p, Z_INT)) pins |= Z80_INT;
    if (!pin_in(s, p, Z_NMI)) pins |= Z80_NMI;
    if (!pin_in(s, p, Z_WAIT)) pins |= Z80_WAIT;
    if (!pin_in(s, p, Z_RESET)) pins |= Z80_RES;
    if (!pin_in(s, p, Z_BUSRQ)) pins |= Z80_BUSRQ;
    z->in_reset = (pins & Z80_RES) != 0;
    uint64_t out = z80_tick(&z->cpu, pins);
    if (out != z->cpu_pins) { z->cpu_pins = out; sim_mark_dirty(s, z->p_cpu); }
}

/* ------------------------------------------------------------------------ */
/* 74S04 with the crystal (9D): the machine drives the crystal node (gate 2's output, pin 4)              */
/* ------------------------------------------------------------------------ */

static void s04_eval(sim_t *s, part_t *p) {
    mtx500_t *z = MTX(p->user);
    static const int g[6][2] = { {1, 2}, {3, 4}, {5, 6}, {9, 8}, {11, 10}, {13, 12} };
    for (int i = 0; i < 6; i++) if (i != 1) pin_out(s, p, g[i][1], DRV_BIT(!pin_in(s, p, g[i][0])));
    pin_out(s, p, 4, DRV_BIT(z->xtal));      /* gate 2 is the crystal's driver: the machine's level */
}
static const part_type_t PT_MTX_S04 = { "74S04",
    "1A:T 1Y:O 2A:T 2Y:O 3A:T 3Y:O GND:P 4Y:O 4A:T 5Y:O 5A:T 6Y:O 6A:T VCC:P", s04_eval, 0, 0, 0, TECH_TTL };

/* ------------------------------------------------------------------------ */
/* CD4070B quad exclusive OR (9C): gates 1+2, 5+6 -> 4, 8+9 -> 10, 12+13 -> 11                              */
/* ------------------------------------------------------------------------ */

static void x4070_eval(sim_t *s, part_t *p) {
    static const int g[4][3] = { {1, 2, 3}, {5, 6, 4}, {8, 9, 10}, {12, 13, 11} };
    for (int i = 0; i < 4; i++) pin_out(s, p, g[i][2], DRV_BIT(pin_in(s, p, g[i][0]) ^ pin_in(s, p, g[i][1])));
}
static const part_type_t PT_CD4070 = { "CD4070",
    "A:T B:T J:O K:O C:T D:T VSS:P E:T F:T L:O M:O G:T H:T VDD:P", x4070_eval, 0, 0, 0, TECH_CMOS };

/* ------------------------------------------------------------------------ */
/* ROMs: IC46 (16K, 27128 pin-out: OS and BASIC) and IC45 (8K, 2764 pin-out: ASSEM). /CE pin 20, /OE pin 22  */
/* ------------------------------------------------------------------------ */

static const int rom_addr_pins[14] = { 10, 9, 8, 7, 6, 5, 4, 3, 25, 24, 21, 23, 2, 26 };
static const int rom_data_pins[8] = { 11, 12, 13, 15, 16, 17, 18, 19 };
static void rom_eval_n(sim_t *s, part_t *p, int abits, const uint8_t *data) {
    mtx500_t *z = MTX(p->user);
    (void)z;
    bool selected = !pin_in(s, p, 20) && !pin_in(s, p, 22);
    unsigned a = selected ? part_read_bus(s, p, rom_addr_pins, abits) : 0;
    uint8_t v = data ? data[a] : 0xFF;
    part_drive_bus(s, p, rom_data_pins, 8, v, selected);
}
static void rom16_eval(sim_t *s, part_t *p) { rom_eval_n(s, p, 14, MTX(p->user)->rom); }
static void rom8_eval(sim_t *s, part_t *p) { rom_eval_n(s, p, 13, MTX(p->user)->romb); }
static const part_type_t PT_MTX_ROM16 = { "27128 ROM",
    "VPP:m A12:M A7:M A6:M A5:M A4:M A3:M A2:M A1:M A0:M D0:O D1:O D2:O GND:P D3:O D4:O D5:O D6:O "
    "D7:O /CE:M A10:M /OE:M A11:M A9:M A8:M A13:M /PGM:m VCC:P", rom16_eval, 0, 0, 0, TECH_NMOS };
static const part_type_t PT_MTX_ROM8 = { "2764 ROM",
    "VPP:m A12:M A7:M A6:M A5:M A4:M A3:M A2:M A1:M A0:M D0:O D1:O D2:O GND:P D3:O D4:O D5:O D6:O "
    "D7:O /CE:M A10:M /OE:M A11:M A9:M A8:M NC:m /PGM:m VCC:P", rom8_eval, 0, 0, 0, TECH_NMOS };

/* ------------------------------------------------------------------------ */
/* PAL14L4 (6A): the memory map. The INPUT pins are measured on David's board (A13 A14 A15 P2 R1 R2 P1 /MREQ /RD +5V P0 RECPM P3 R0); the logic is inferred */
/* equations are what the MTX's map needs (ROM mode: $0000-1FFF the OS, $2000-3FFF BASIC when R=0, the 8K ROM or an external ROM otherwise;     */
/* RAM mode: RAM everywhere). O1 /CEA, O2 low for a ROM B / external ROM access, O3 the DRAM's row bit 7 (A15), O4 low for a RAM access.      */
/* ------------------------------------------------------------------------ */

static void pal_eval(sim_t *s, part_t *p) {
    bool a13 = pin_in(s, p, 1), a14 = pin_in(s, p, 2), a15 = pin_in(s, p, 3), mreq = !pin_in(s, p, 8), rd = !pin_in(s, p, 9), ram_mode = pin_in(s, p, 13);
    int r = pin_in(s, p, 19) | (pin_in(s, p, 5) << 1) | (pin_in(s, p, 6) << 2);                       /* R0 R1 R2 */
    int pg = pin_in(s, p, 12) | (pin_in(s, p, 7) << 1) | (pin_in(s, p, 4) << 2) | (pin_in(s, p, 18) << 3);   /* P0 P1 P2 P3 */
    bool win = !ram_mode && !a15 && !a14;                   /* $0000-3FFF with the ROMs in */
    bool cea = win && mreq && rd && (!a13 || r == 0);
    bool x = win && mreq && rd && a13 && r != 0;
    bool ram = mreq && !win && (pg == 0 || (a15 && a14)); /* the internal 64K: page 0, and the top 16K always */
    pin_out(s, p, 17, DRV_BIT(!cea));
    pin_out(s, p, 16, DRV_BIT(!x));
    pin_out(s, p, 15, DRV_BIT(a15));
    pin_out(s, p, 14, DRV_BIT(!ram));
}
static const part_type_t PT_MTX_PAL = { "PAL14L4",
    "I1:T I2:T I3:T I4:T I5:T I6:T I7:T I8:T I9:T GND:P I10:T I11:T I12:T O4:O O3:O O2:O O1:O I13:T I14:T VCC:P", pal_eval, 0, 0, 0, TECH_TTL };

/* ------------------------------------------------------------------------ */
/* Z80 CTC (8A): channels 0-2 on the VDP interrupt, CK13 and CK13; channel 3 on CT3                           */
/* ------------------------------------------------------------------------ */

typedef struct { z80ctc_t ctc; uint8_t clk_prev, io_done, vec, rdata, m1_seen, last_op, int_out; } ctc_state_t;
static const int ct_data_pins[8] = { 25, 26, 27, 28, 1, 2, 3, 4 };
enum { CT_RD = 6, CT_ZC0 = 7, CT_ZC1 = 8, CT_ZC2 = 9, CT_IORQ = 10, CT_IEO = 11, CT_INT = 12, CT_IEI = 13, CT_M1 = 14, CT_CLK = 15, CT_CE = 16,
       CT_RESET = 17, CT_CS0 = 18, CT_CS1 = 19, CT_TRG3 = 20, CT_TRG2 = 21, CT_TRG1 = 22, CT_TRG0 = 23 };

static void ct_eval(sim_t *s, part_t *p) {
    ctc_state_t *st = p->state;
    bool iorq = !pin_in(s, p, CT_IORQ), m1 = !pin_in(s, p, CT_M1), rd = !pin_in(s, p, CT_RD), ce = !pin_in(s, p, CT_CE);
    bool drive = iorq && ((m1 && st->io_done == 2) || (!m1 && ce && rd && st->io_done == 1));
    part_drive_bus(s, p, ct_data_pins, 8, st->rdata, drive);
    pin_out(s, p, CT_ZC0, DRV_BIT(z80ctc_zc(&st->ctc, 0)));
    pin_out(s, p, CT_ZC1, DRV_BIT(z80ctc_zc(&st->ctc, 1)));
    pin_out(s, p, CT_ZC2, DRV_BIT(z80ctc_zc(&st->ctc, 2)));
    pin_out(s, p, CT_IEO, DRV_BIT(!z80ctc_int(&st->ctc) && pin_in(s, p, CT_IEI)));
    pin_out(s, p, CT_INT, st->int_out ? DRV_LO : DRV_PULLUP);
}
static void ct_commit(sim_t *s, part_t *p) {
    ctc_state_t *st = p->state;
    int self = (int)(p - s->parts);
    if (!pin_in(s, p, CT_RESET)) { z80ctc_reset(&st->ctc); st->io_done = 0; st->int_out = 0; sim_mark_dirty(s, self); return; }
    int ck = pin_in(s, p, CT_CLK);
    bool iorq = !pin_in(s, p, CT_IORQ), m1 = !pin_in(s, p, CT_M1), rd = !pin_in(s, p, CT_RD), ce = !pin_in(s, p, CT_CE);
    if (iorq && m1) {                                   /* interrupt acknowledge */
        if (!st->io_done && z80ctc_int(&st->ctc) && pin_in(s, p, CT_IEI)) { st->rdata = z80ctc_ack(&st->ctc); st->io_done = 2; sim_mark_dirty(s, self); }
    } else if (iorq && ce) {
        int ch = pin_in(s, p, CT_CS0) | (pin_in(s, p, CT_CS1) << 1);
        if (!st->io_done) {
            if (rd) { st->rdata = z80ctc_read(&st->ctc, ch); st->io_done = 1; sim_mark_dirty(s, self); }
            else { z80ctc_write(&st->ctc, ch, (uint8_t)part_read_bus(s, p, ct_data_pins, 8)); st->io_done = 3; sim_mark_dirty(s, self); }
        }
    } else if (!iorq) {
        if (st->io_done) { st->io_done = 0; sim_mark_dirty(s, self); }
    }
    /* RETI: ED 4D seen on an opcode fetch (M1 and RD low, IORQ high) */
    if (m1 && rd && !iorq) {
        if (!st->m1_seen) {
            st->m1_seen = 1;
            uint8_t d = (uint8_t)part_read_bus(s, p, ct_data_pins, 8);
            if (st->last_op == 0xED && d == 0x4D) z80ctc_reti(&st->ctc);
            st->last_op = d;
        }
    } else if (!m1) st->m1_seen = 0;
    z80ctc_trg(&st->ctc, 0, pin_in(s, p, CT_TRG0));
    z80ctc_trg(&st->ctc, 1, pin_in(s, p, CT_TRG1));
    z80ctc_trg(&st->ctc, 2, pin_in(s, p, CT_TRG2));
    z80ctc_trg(&st->ctc, 3, pin_in(s, p, CT_TRG3));
    if (ck && !st->clk_prev) z80ctc_clk(&st->ctc);
    st->clk_prev = (uint8_t)ck;
    uint8_t io = z80ctc_int(&st->ctc);
    if (io != st->int_out) { st->int_out = io; sim_mark_dirty(s, self); }
    sim_mark_dirty(s, self);
}
static void ct_reset(sim_t *s, part_t *p) { (void)s; ctc_state_t *st = p->state; memset(st, 0, sizeof(*st)); z80ctc_reset(&st->ctc); }
static const part_type_t PT_MTX_CTC = { "Z80 CTC",
    "D4:X D5:X D6:X D7:X VCC:P /RD:T ZC0:O ZC1:O ZC2:O /IORQ:T IEO:O /INT:O IEI:T /M1:T CLK:m /CE:T /RESET:T CS0:T CS1:T "
    "TRG3:T TRG2:T TRG1:T TRG0:T GND:P D0:X D1:X D2:X D3:X", ct_eval, ct_commit, ct_reset, sizeof(ctc_state_t), TECH_NMOS };

/* ------------------------------------------------------------------------ */
/* TMS9929A (9F): the CPU port, the interrupt and the picture; video RAM through the 4116s on the board        */
/* ------------------------------------------------------------------------ */

/* The VDP's own memory cycle.  Every video RAM access the core makes (the CPU port and the picture fetches) is a real dynamic-RAM cycle on the
 * board: the VDP puts the row address on AD0-AD7 and takes /RAS low, puts the column address and R/W, takes /CAS low, then reads (or drives) RD0-RD7,
 * and releases everything.  The eight 4116s on the board see it through the nets, so an open address line, a shorted RAS, a missing chip or a dead
 * data bit changes what comes back.  The cycle runs synchronously inside the commit (settle, then commit the 4116s by hand); the board is left in
 * precharge afterwards.  'seen' keeps the last value the VDP saw for each address: it is what the screen dump shows. */
typedef struct {
    tms9929_t vdp; double acc; uint8_t io_done, rdata;
    uint8_t ras, cas, rw, ad, rd_en, rdv;        /* what the VDP drives on the memory bus */
    sim_t *s; part_t *self; int vr_part[8]; int nvr;
    uint8_t seen[16384];
} vdp_state_t;
static const int vd_data_pins[8] = { 17, 18, 19, 20, 21, 22, 23, 24 };
static const int vd_rd_pins[8] = { 32, 31, 30, 29, 28, 27, 26, 25 };      /* RD0..RD7 */
enum { VD_MODE = 13, VD_CSW = 14, VD_CSR = 15, VD_INT = 16 };
static void vd_eval(sim_t *s, part_t *p) {
    vdp_state_t *st = p->state;
    bool rd = !pin_in(s, p, VD_CSR);
    part_drive_bus(s, p, vd_data_pins, 8, st->rdata, rd && st->io_done == 1);
    pin_out(s, p, VD_INT, tms9929_int(&st->vdp) ? DRV_LO : DRV_HI);
    pin_out(s, p, 1, DRV_BIT(st->ras)); pin_out(s, p, 2, DRV_BIT(st->cas)); pin_out(s, p, 11, DRV_BIT(st->rw));
    for (int i = 0; i < 8; i++) pin_out(s, p, 10 - i, DRV_BIT((st->ad >> i) & 1));
    part_drive_bus(s, p, vd_rd_pins, 8, st->rdv, st->rd_en);
}
static void vd_bus(vdp_state_t *st) { sim_mark_dirty(st->s, (int)(st->self - st->s->parts)); sim_settle(st->s); }
static void vd_commit_ram(vdp_state_t *st) {
    sim_t *s = st->s;
    if (!st->nvr) {
        for (int i = 0; i < s->nparts && st->nvr < 8; i++) if (s->parts[i].commit == PT_4116.commit) st->vr_part[st->nvr++] = i;
    }
    for (int i = 0; i < st->nvr; i++) { part_t *q = &s->parts[st->vr_part[i]]; if (!q->dead) q->commit(s, q); }
    sim_settle(s);
}
static uint8_t vd_cycle(vdp_state_t *st, uint16_t a, bool write, uint8_t data) {
    sim_t *s = st->s; part_t *p = st->self;
    uint8_t got = 0;
    st->ad = (uint8_t)(a & 0x7F); st->rw = 1; vd_bus(st);                      /* row address */
    st->ras = 0; vd_bus(st); vd_commit_ram(st);                                /* /RAS falls: the row is latched */
    st->ad = (uint8_t)((a >> 7) & 0x7F); st->rw = !write;                      /* column address, R/W */
    if (write) { st->rdv = data; st->rd_en = 1; }
    vd_bus(st);
    st->cas = 0; vd_bus(st); vd_commit_ram(st);                                /* /CAS falls: read or write */
    if (!write) got = (uint8_t)part_read_bus(s, p, vd_rd_pins, 8);
    st->cas = 1; st->ras = 1; st->rw = 1; st->rd_en = 0; vd_bus(st); vd_commit_ram(st);   /* precharge */
    return got;
}
static uint8_t vd_vr(void *ctx, uint16_t a) { vdp_state_t *st = ctx; uint8_t v = vd_cycle(st, a, false, 0); st->seen[a & 0x3FFF] = v; return v; }
static void vd_vw(void *ctx, uint16_t a, uint8_t v) { vdp_state_t *st = ctx; vd_cycle(st, a, true, v); st->seen[a & 0x3FFF] = v; }
static void vd_commit(sim_t *s, part_t *p) {
    vdp_state_t *st = p->state;
    int self = (int)(p - s->parts);
    st->s = s; st->self = p; st->vdp.ctx = st; st->vdp.vr = vd_vr; st->vdp.vw = vd_vw;
    bool rd = !pin_in(s, p, VD_CSR), wr = !pin_in(s, p, VD_CSW);
    int mode = pin_in(s, p, VD_MODE);
    bool before = tms9929_int(&st->vdp);
    if (rd && !st->io_done) { st->rdata = tms9929_read(&st->vdp, mode); st->io_done = 1; sim_mark_dirty(s, self); }
    else if (wr && !st->io_done) { tms9929_write(&st->vdp, mode, (uint8_t)part_read_bus(s, p, vd_data_pins, 8)); st->io_done = 2; }
    else if (!rd && !wr) st->io_done = 0;
    st->acc += 5343750.0 / (MTX_FREQ * 2.0);
    while (st->acc >= 1.0) { st->acc -= 1.0; tms9929_tick(&st->vdp); }
    if (tms9929_int(&st->vdp) != before || rd) sim_mark_dirty(s, self);
}
static void vd_reset(sim_t *s, part_t *p) { (void)s; vdp_state_t *st = p->state; memset(st, 0, sizeof(*st)); tms9929_reset(&st->vdp); st->ras = st->cas = st->rw = 1; }
static const part_type_t PT_MTX_VDP = { "TMS9929A",
    "RAS:O CAS:O AD7:O AD6:O AD5:O AD4:O AD3:O AD2:O AD1:O AD0:O R/W:O GND:P MODE:T /CSW:T /CSR:T /INT:O CD0:X CD1:X CD2:X CD3:X "
    "CD4:X CD5:X CD6:X CD7:X RD7:X RD6:X RD5:X RD4:X RD3:X RD2:X RD1:X RD0:X VDPV:P RESET:T B-Y:O Y:O VCC:P R-Y:O XTAL2A:m XTAL2B:m",
    vd_eval, vd_commit, vd_reset, sizeof(vdp_state_t), TECH_NMOS };

/* ------------------------------------------------------------------------ */
/* SN76489A (5E): /WE pin 5, /CE pin 6, data D0 (the least significant) on pin 10 ... D7 on pin 3, clock pin 14                  */
/* ------------------------------------------------------------------------ */

typedef struct { sn76489_t sn; uint8_t clk_prev, io_done; uint8_t lvl; } sn_state_t;
static const int sn_data_pins[8] = { 10, 11, 12, 13, 15, 1, 2, 3 };
static void sn_eval(sim_t *s, part_t *p) {
    sn_state_t *st = p->state;
    pin_out(s, p, 7, DRV_BIT(st->lvl));
}
static void sn_commit(sim_t *s, part_t *p) {
    sn_state_t *st = p->state;
    int self = (int)(p - s->parts);
    bool we = !pin_in(s, p, 5), ce = !pin_in(s, p, 6);
    if (we && ce) {
        if (!st->io_done) { sn76489_write(&st->sn, (uint8_t)part_read_bus(s, p, sn_data_pins, 8)); st->io_done = 1; }
    } else st->io_done = 0;
    int ck = pin_in(s, p, 14);
    if (ck && !st->clk_prev) {
        sn76489_tick(&st->sn);
        uint8_t lv = sn76489_output(&st->sn) > 0.0001f;
        if (lv != st->lvl) { st->lvl = lv; sim_mark_dirty(s, self); }
    }
    st->clk_prev = (uint8_t)ck;
}
static void sn_reset(sim_t *s, part_t *p) { (void)s; sn_state_t *st = p->state; memset(st, 0, sizeof(*st)); sn76489_reset(&st->sn); }
static const part_type_t PT_MTX_SN = { "SN76489A",
    "D5:T D6:T D7:T READY:T /WE:T /CE:T AUDIO:O GND:P NC:T D0:T D1:T D2:T D3:T CLOCK:m D4:T VCC:P", sn_eval, sn_commit, sn_reset, sizeof(sn_state_t), TECH_NMOS };

/* ------------------------------------------------------------------------ */
/* The board                                                                 */
/* ------------------------------------------------------------------------ */

static const part_def_t mtx_part_defs[] = {
#include "mtx500_parts.inc"
};

static const conn_def_t mtx_conn_defs[] = {
    { "J1", "KEYBOARD", "1=KB9 2=KB8 3=KB7 4=KB6 5=KB5 6=KB4 7=KB3 8=KB2 9=KB1 10=KB0 11=DR0 12=DR1 13=DR2 14=DR3 15=DR4 16=DR5 17=DR6 18=DR7 19=J1_19" },
    { "J6", "PRINTER", "1=STROBE 2=PRD0 3=PRD1 4=PRD2 5=PRD3 6=PRD4 7=PRD5 8=PRD6 9=PRD7 11=BUSY 12=PE 13=SLCT 32=ERROR" },
    { "J7", "USER_PORT", "5=OTSTB 10=INSTB" },
    { "J10", "EXPANSION_BUS", "1=GROM 2=A1 3=A3 4=A5 6=A6 7=A8 8=A10 9=A12 10=A14 11=D0 12=D2 13=D4 14=D6 15=+5V 16=+12V 17=GND 18=RESET 19=IORQ 20=WR 21=PHI "
                              "22=HALT 23=WAIT 24=NMI 25=IEO 26=P1 27=P3 28=R1 29=RECPM 30=SERP2 31=A0 32=A2 33=A4 34=GND 36=A7 37=A9 38=A11 39=A13 40=A15 "
                              "41=D1 42=D3 43=D5 44=D7 45=+5V 46=-5V 47=GND 48=MREQ 49=RD 50=M1 51=RFSH 52=BUSAK 53=BUSRQ 54=INT 55=P0 56=P2 57=R0 58=R2 59=SERP1 60=GND" },
};

static int mtx_rail_of(const char *name) {
    if (!strcmp(name, "GND") || !strcmp(name, "VDPGND")) return RAIL_GND;
    if (!strcmp(name, "+5V")) return RAIL_VCC;
    return RAIL_NONE;
}
static int mtx_kind_of(const char *ref) {
    if (ref[0] == 'U' && ref[1] >= '0' && ref[1] <= '9') return PART_IC;
    if (ref[0] == 'R' && ref[1] >= '0' && ref[1] <= '9') return PART_RESISTOR;
    if (!strncmp(ref, "LK", 2)) return PART_LINK;
    if (ref[0] == 'J') return PART_CONNECTOR;
    return PART_OTHER;
}

static part_t *mtx_find(board_t *b, const char *ref) {
    int i = sim_find_part(&b->sim, ref);
    return i >= 0 ? &b->sim.parts[i] : NULL;
}
static int mtx_pin_of(board_t *b, const char *ref, int number) {
    part_t *p = mtx_find(b, ref);
    return p ? part_pin(p, number) : -1;
}
static void mtx_make_element(board_t *b, const char *ref, int pin_a, int pin_b, int type) {
    part_t *p = mtx_find(b, ref);
    if (!p || part_pin(p, pin_a) < 0 || part_pin(p, pin_b) < 0) return;
    resistor_state_t *st = p->state;
    if (!st) { st = calloc(1, sizeof(*st)); p->state = st; p->state_size = sizeof(*st); }
    p->kind = PART_RESISTOR;
    st->nel = 1;
    st->el[0] = (element_t){ part_pin(p, pin_a), part_pin(p, pin_b), EL_ANALOG };
    element_set_type(&b->sim, p, 0, type);
}

/* Key codes: the character it types, or these */
enum { K_UP = 0x81, K_RIGHT, K_DOWN, K_LEFT, K_HOME, K_END, K_PGUP, K_PGDN, K_INS, K_DEL, K_SHIFT, K_CTRL, K_CAPS, K_BRK, K_F0 = 0x90 };

/* The MTX matrix: scan = (drive line << 4) | sense line (as MEMU lists it) */
static void mtx_init_keymap(mtx500_t *z) {
    kbd_init(&z->kbd, 1);
    kbd_register_modifier(&z->kbd, 0, 6, 0);     /* shift */
    kbd_register_modifier(&z->kbd, 1, 2, 0);     /* control */
    static const struct { int key, scan; } keys[] = {
        { 0x08, 0x18 }, { 0x09, 0x28 }, { 0x0A, 0x36 }, { 0x0D, 0x56 }, { 0x1B, 0x10 }, { ' ', 0x78 }, { '#', 0x55 }, { '\'', 0x35 }, { ',', 0x64 },
        { '-', 0x05 }, { '.', 0x74 }, { '/', 0x65 }, { '0', 0x15 }, { '1', 0x00 }, { '2', 0x11 }, { '3', 0x01 }, { '4', 0x12 }, { '5', 0x02 },
        { '6', 0x13 }, { '7', 0x03 }, { '8', 0x14 }, { '9', 0x04 }, { ';', 0x45 }, { '=', 0x16 }, { '[', 0x26 }, { '\\', 0x06 }, { ']', 0x46 },
        { 'a', 0x50 }, { 'b', 0x72 }, { 'c', 0x71 }, { 'd', 0x51 }, { 'e', 0x31 }, { 'f', 0x42 }, { 'g', 0x52 }, { 'h', 0x43 }, { 'i', 0x24 },
        { 'j', 0x53 }, { 'k', 0x44 }, { 'l', 0x54 }, { 'm', 0x73 }, { 'n', 0x63 }, { 'o', 0x34 }, { 'p', 0x25 }, { 'q', 0x30 }, { 'r', 0x22 },
        { 's', 0x41 }, { 't', 0x32 }, { 'u', 0x33 }, { 'v', 0x62 }, { 'w', 0x21 }, { 'x', 0x61 }, { 'y', 0x23 }, { 'z', 0x70 },
        { K_LEFT, 0x37 }, { K_RIGHT, 0x47 }, { K_UP, 0x27 }, { K_DOWN, 0x67 }, { K_PGUP, 0x07 }, { K_PGDN, 0x77 }, { K_HOME, 0x57 }, { K_END, 0x17 },
        { K_INS, 0x76 }, { K_DEL, 0x38 }, { K_BRK, 0x08 }, { K_SHIFT, 0x60 }, { K_CTRL, 0x20 }, { K_CAPS, 0x40 },
        { K_F0 + 1, 0x09 }, { K_F0 + 2, 0x29 }, { K_F0 + 3, 0x59 }, { K_F0 + 4, 0x79 }, { K_F0 + 5, 0x19 }, { K_F0 + 6, 0x39 }, { K_F0 + 7, 0x49 }, { K_F0 + 8, 0x69 } };
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
        int k = keys[i].key, drive = keys[i].scan >> 4, sense = keys[i].scan & 15;
        kbd_register_key(&z->kbd, k, drive, sense, 0);
        if (k >= 'a' && k <= 'z') kbd_register_key(&z->kbd, k - 32, drive, sense, 1);       /* shifted: the capital */
    }
    static const struct { char sh; char base; } shifted[] = { { '!', '1' }, { '"', '2' }, { '$', '4' }, { '%', '5' }, { '&', '6' }, { '(', '8' }, { ')', '9' }, { '+', '=' },
        { '<', ',' }, { '>', '.' }, { '?', '/' }, { ':', ';' }, { '_', '-' } };
    for (size_t i = 0; i < sizeof(shifted) / sizeof(shifted[0]); i++)
        for (size_t k = 0; k < sizeof(keys) / sizeof(keys[0]); k++)
            if (keys[k].key == shifted[i].base) kbd_register_key(&z->kbd, shifted[i].sh, keys[k].scan >> 4, keys[k].scan & 15, 1);
}

/* ROMs: roms/mtx500/os.rom + basic.rom (8192 bytes each, the 16K IC46) and assem.rom (8192 bytes, IC45); not shipped: they are Memotech's */
static bool mtx_load8(const char *name, uint8_t *dst) {
    static const char *const dirs[] = { "roms/mtx500", "roms", "." };
    for (size_t d = 0; d < sizeof(dirs) / sizeof(dirs[0]); d++) {
        char path[1024];
        snprintf(path, sizeof(path), "%s/%s", dirs[d], name);
        FILE *f = fopen(path, "rb");
        if (!f) continue;
        uint8_t buf[8193];
        size_t got = fread(buf, 1, sizeof(buf), f);
        fclose(f);
        if (got == 8192) { memcpy(dst, buf, 8192); return true; }
    }
    return false;
}
static void mtx_find_roms(board_t *b) {
    mtx500_t *z = MTX(b);
    memset(z->rom, 0xFF, sizeof(z->rom));
    memset(z->romb, 0xFF, sizeof(z->romb));
    z->rom_ok = mtx_load8("os.rom", z->rom) && mtx_load8("basic.rom", z->rom + 8192);
    mtx_load8("assem.rom", z->romb);
}

static void mtx_create(board_t *b) {
    mtx500_t *z = MTX(b);
    sim_t *s = &b->sim;
    z->p_cpu = sim_find_part(s, "U10A");
    z->p_ctc = sim_find_part(s, "U8A");
    z->p_vdp = sim_find_part(s, "U9F");
    z->p_sn = sim_find_part(s, "U5E");
    z->p_pal = sim_find_part(s, "U6A");
    z->p_rom = sim_find_part(s, "U9H");
    z->p_romb = sim_find_part(s, "U8H");
    z->pin_clk = part_pin(&s->parts[z->p_cpu], Z_CLK);
    for (int i = 0; i < s->nparts; i++) s->parts[i].user = b;
    mtx_find_roms(b);
    /* the diodes: the keyboard drive diodes (D1-D8: anode on the key side) and the three ROM select diodes (anode on the common node) */
    for (int i = 1; i <= 8; i++) { char ref[8]; snprintf(ref, sizeof(ref), "D%d", i); mtx_make_element(b, ref, 1, 2, EL_DIODE); }
    mtx_make_element(b, "DDR0", 1, 2, EL_DIODE); mtx_make_element(b, "DDR1", 1, 2, EL_DIODE); mtx_make_element(b, "DDR2", 1, 2, EL_DIODE);
    /* the RAS/CAS timing chain: R14/C6 and R15/C5 delay MPX and CAS by a step each */
    mtx_make_element(b, "R14", 1, 2, EL_DELAY);
    mtx_make_element(b, "R15", 1, 2, EL_DELAY);
    for (int d = 0; d < 8; d++) z->pin_dr[d] = mtx_pin_of(b, "J1", 11 + d);
    for (int k = 0; k < 10; k++) z->pin_kb[k] = mtx_pin_of(b, "J1", 10 - k);
    z->pin_rstg = mtx_pin_of(b, "R64", 2);                  /* the reset RC node (C? and R16), held low at power on */
    b->pin_reset = mtx_pin_of(b, "J10", 18);                /* the RESET button pulls /RESET (expansion pin A18) to ground */
    b->pin_reset_gnd = mtx_pin_of(b, "J10", 17);
    mtx_init_keymap(z);
    memset(z->key_matrix, 0, sizeof(z->key_matrix));
    char name[16];
    int bit = 0;
    static const struct { const char *fmt; int n; } buses[] = { { "A%d", 16 }, { "D%d", 8 }, { "MPA%d", 8 } };
    for (size_t k = 0; k < sizeof(buses) / sizeof(buses[0]); k++)
        for (int i = 0; i < buses[k].n; i++) {
            snprintf(name, sizeof(name), buses[k].fmt, i);
            sim_set_bus_bit(s, sim_find_net(s, name), bit++);
        }
}

static void mtx_power_on(board_t *b) {
    mtx500_t *z = MTX(b);
    z->cpu_pins = z80_init(&z->cpu);
    z->in_reset = true;
    z->clk = 0;
    z->xtal = 0;
    z->reset_until = MTX_RES_STEPS;
    memset(b->screen, 0, (size_t)MTX_SCREEN_W * MTX_SCREEN_H * sizeof(uint32_t));
}

static void mtx_joins(board_t *b) {
    mtx500_t *z = MTX(b);
    sim_t *s = &b->sim;
    for (int k = 0; k < 10; k++)
        for (int d = 0; d < 8; d++) {
            if (!((z->key_matrix[k] >> d) & 1)) continue;
            int dp = z->pin_dr[d], kp = z->pin_kb[k];
            if (dp < 0 || kp < 0 || s->pins[dp].fault == PF_OPEN || s->pins[kp].fault == PF_OPEN) continue;
            sim_join(s, s->pins[dp].net, s->pins[kp].net);
        }
}

static void mtx_sync_keys(board_t *b) {
    mtx500_t *z = MTX(b);
    bool changed = false;
    for (int k = 0; k < 10; k++) {
        uint16_t m = z->kbd.scanout_column_masks[k];
        if (m != z->key_matrix[k]) { z->key_matrix[k] = m; changed = true; }
    }
    if (changed) board_rebuild(b);
}
static void mtx_key_down(board_t *b, int key) { kbd_key_down(&MTX(b)->kbd, key); mtx_sync_keys(b); }
static void mtx_key_up(board_t *b, int key) { kbd_key_up(&MTX(b)->kbd, key); mtx_sync_keys(b); }
static void mtx_frame_update(board_t *b, uint32_t us) { kbd_update(&MTX(b)->kbd, us); mtx_sync_keys(b); }

static int mtx_host_key(int keycode) {
    switch (keycode) {
    case SAPP_KEYCODE_ENTER: case SAPP_KEYCODE_KP_ENTER: return 0x0D;
    case SAPP_KEYCODE_BACKSPACE: return 0x08;
    case SAPP_KEYCODE_ESCAPE: return 0x1B;
    case SAPP_KEYCODE_TAB: return 0x09;
    case SAPP_KEYCODE_LEFT: return K_LEFT;
    case SAPP_KEYCODE_RIGHT: return K_RIGHT;
    case SAPP_KEYCODE_UP: return K_UP;
    case SAPP_KEYCODE_DOWN: return K_DOWN;
    case SAPP_KEYCODE_HOME: return K_HOME;
    case SAPP_KEYCODE_END: return K_END;
    case SAPP_KEYCODE_PAGE_UP: return K_PGUP;
    case SAPP_KEYCODE_PAGE_DOWN: return K_PGDN;
    case SAPP_KEYCODE_INSERT: return K_INS;
    case SAPP_KEYCODE_DELETE: return K_DEL;
    case SAPP_KEYCODE_PAUSE: return K_BRK;
    case SAPP_KEYCODE_LEFT_SHIFT: case SAPP_KEYCODE_RIGHT_SHIFT: return K_SHIFT;
    case SAPP_KEYCODE_LEFT_CONTROL: case SAPP_KEYCODE_RIGHT_CONTROL: return K_CTRL;
    case SAPP_KEYCODE_CAPS_LOCK: return K_CAPS;
    case SAPP_KEYCODE_F1: return K_F0 + 1; case SAPP_KEYCODE_F2: return K_F0 + 2; case SAPP_KEYCODE_F3: return K_F0 + 3; case SAPP_KEYCODE_F4: return K_F0 + 4;
    case SAPP_KEYCODE_F5: return K_F0 + 5; case SAPP_KEYCODE_F6: return K_F0 + 6; case SAPP_KEYCODE_F7: return K_F0 + 7; case SAPP_KEYCODE_F8: return K_F0 + 8;
    default: return 0;
    }
}
static int mtx_host_char(int c) { return c; }

static void mtx_monitor(board_t *b, uint32_t *out) {
    mtx500_t *z = MTX(b);
    part_t *vp = &b->sim.parts[z->p_vdp];
    const tms9929_t *v = &((vdp_state_t *)vp->state)->vdp;
    b->no_signal = vp->dead;
    for (int y = 0; y < MTX_SCREEN_H; y++)
        for (int x = 0; x < MTX_SCREEN_W; x++) {
            int py = y - 32, px = x - 32;
            uint32_t c;
            if (py >= 0 && py < TMS_H && px >= 0 && px < TMS_W) {
                int n = v->pix[py][px];
                c = tms9929_palette[n ? n : (v->backdrop[py] & 15)];
            } else c = tms9929_palette[v->reg[7] & 15];
            if (vp->dead) {
                b->snow_seed = b->snow_seed * 1103515245u + 12345u;
                uint32_t g = ((b->snow_seed >> 24) & 0xFF) * 3 / 4;
                c = (g << 16) | (g << 8) | g;
            }
            /* the palette is 0xRRGGBB, the screen buffer is 0xAABBGGRR */
            out[y * MTX_SCREEN_W + x] = 0xFF000000u | ((c & 0xFF) << 16) | (c & 0xFF00) | ((c >> 16) & 0xFF);
        }
}

/* ------------------------------------------------------------------------ */
/* Time                                                                      */
/* ------------------------------------------------------------------------ */

static void mtx_step(board_t *b) {
    mtx500_t *z = MTX(b);
    sim_t *s = &b->sim;
    z->xtal = (uint8_t)!z->xtal;
    int osc = sim_find_part(s, "U9D");
    if (osc >= 0) sim_mark_dirty(s, osc);
    sim_settle(s);
    int clk = sim_read(s, z->pin_clk);
    if (clk != z->clk) {
        z->clk = clk;
        cz_edge(b, clk);
        sim_settle(s);
    }
    sim_commit(s);
    sim_settle(s);
    board_sample(b);
}

static void mtx_run(board_t *b, int cycles) {
    mtx500_t *z = MTX(b);
    sim_t *s = &b->sim;
    for (int i = 0; i < cycles; i++) {
        s->cycle++;
        sim_drive(s, z->pin_rstg, (s->cycle * 2) < z->reset_until ? DRV_LO : DRV_Z);
        for (int k = 0; k < MTX_STEPS_PER_CYCLE; k++) mtx_step(b);
    }
}

static void mtx_destroy(board_t *b) { (void)b; }

static const char *mtx_cpu_status(board_t *b) {
    const mtx500_t *z = MTX(b);
    if (b->sim.parts[z->p_cpu].dead) return "dead";
    if (!z->rom_ok) return "no ROM (put os.rom and basic.rom, 8192 bytes each, in roms/mtx500)";
    return z->in_reset ? "in reset" : "running";
}

static void mtx_cpu_regs(board_t *b, char *buf, int len) {
    const z80_t *c = &MTX(b)->cpu;
    snprintf(buf, (size_t)len, "PC=%04X SP=%04X AF=%04X BC=%04X DE=%04X HL=%04X IX=%04X IY=%04X",
             c->pc, c->sp, c->af, c->bc, c->de, c->hl, c->ix, c->iy);
}

static const file_kind_t *mtx_file_kind(const char *path, char *info, int len, bool *bad) {
    (void)path; (void)info; (void)len; (void)bad;
    return NULL;
}
static bool mtx_load(board_t *b, const char *path, bool run, char *msg, int msglen) {
    (void)b; (void)path; (void)run;
    snprintf(msg, (size_t)msglen, "the MTX500 doesn't load programs: it is a board to troubleshoot");
    return false;
}

static void mtx_print_text(board_t *b) {
    mtx500_t *z = MTX(b);
    const tms9929_t *v = &((vdp_state_t *)b->sim.parts[z->p_vdp].state)->vdp;
    unsigned nt = (unsigned)(v->reg[2] & 0x0F) << 10;
    int cols = (v->reg[1] & 0x10) ? 40 : 32;
    for (int r = 0; r < 24; r++) {
        char line[64];
        for (int c = 0; c < cols; c++) { uint8_t ch = ((vdp_state_t *)b->sim.parts[z->p_vdp].state)->seen[(nt + (unsigned)(r * cols + c)) & 0x3FFF]; line[c] = (ch >= 32 && ch < 127) ? (char)ch : ' '; }
        line[cols] = 0;
        printf("%s\n", line);
    }
}

const machine_t machine_mtx500 = {
    .id = "mtx500",
    .name = "Memotech MTX500",
    .issue = "4000-04",
    .board_name = "MTX500 4000-04 (netlist from the service manual schematic; PAL input wiring inferred)",
    .size = sizeof(mtx500_t),
    .data = &bd_mtx500,
    .sim = { .rail_of = mtx_rail_of, .kind_of = mtx_kind_of, .cycles_per_us = 4.0 },
    .cpu_hz = MTX_FREQ,
    .cycles_per_frame = MTX_CYCLES_PER_FRAME,
    .steps_per_cycle = MTX_STEPS_PER_CYCLE,
    .screen_w = MTX_SCREEN_W, .screen_h = MTX_SCREEN_H,
    .ready_cycles = 3 * (uint64_t)MTX_FREQ,
    .parts = mtx_part_defs, .nparts = sizeof(mtx_part_defs) / sizeof(mtx_part_defs[0]),
    .conns = mtx_conn_defs, .nconns = sizeof(mtx_conn_defs) / sizeof(mtx_conn_defs[0]),
    .link_resistors = "R9 R35 R36",
    .crystals = "XTAL1 XTAL2",
    .diodes = "D DDR", .jumpers = "", .supplies = "",
    .keys_help = "Keys: type; Left Shift = SHIFT, Ctrl = CTRL, Esc = ESC, Backspace = BACKSPACE, Delete = DEL, Insert = INS, Home, End, PgUp = PAGE, PgDn = CLS, Pause = BRK, F1-F8",
    .reset_help = "Hold to press RESET: pulls /RESET (expansion pin A18) to GND",
    .create = mtx_create,
    .destroy = mtx_destroy,
    .power_on = mtx_power_on,
    .run = mtx_run,
    .joins = mtx_joins,
    .key_down = mtx_key_down,
    .key_up = mtx_key_up,
    .frame_update = mtx_frame_update,
    .host_key = mtx_host_key,
    .host_char = mtx_host_char,
    .monitor = mtx_monitor,
    .files_title = "Open a file",
    .file_kind = mtx_file_kind,
    .load = mtx_load,
    .cpu_status = mtx_cpu_status,
    .cpu_regs = mtx_cpu_regs,
    .print_text = mtx_print_text,
};
