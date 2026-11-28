/* boot.c - the MTX OS, BASIC and ASSEM ROMs on the real chip cores: Z80, Z80 CTC, TMS9929A, SN76489.
 * The memory map follows the MTX's port 0 latch (RELCPMH bit 7, ROM select bits 6-4, RAM page bits 3-0) as MEMU documents it; the port map is the one the
 * schematic's 74LS138s decode (0 memory, 1/2 VDP, 3 tape/sound, 4 printer, 5/6 keyboard, 7 user, 8-B CTC).  No pins or boards: this checks that the cores
 * and ROMs work together, before the pin-level machine.   Run from the repo root: tests/mtx500/run.sh */
#define CHIPS_IMPL
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "chips_common.h"
#include "z80.h"
#include "z80ctc.h"
#include "tms9929.h"
#include "sn76489.h"

static uint8_t os[8192], basic[8192], assem[8192];
static uint8_t ram[4][16384];                   /* 64K: four blocks, as a 512 */
static uint8_t high[8192], vapour[8192];
static uint8_t *rd_[8], *wr_[8];
static uint8_t iobyte;
static z80_t cpu; static z80ctc_t ctc; static tms9929_t *vdp; static sn76489_t snd;

static void load(const char *path, uint8_t *dst) {
    FILE *f = fopen(path, "rb");
    if (!f || fread(dst, 1, 8192, f) != 8192) { fprintf(stderr, "cannot read %s\n", path); exit(2); }
    fclose(f);
}

static void ram_page(int ipage, int iblock) {
    if (iblock < 4) {
        rd_[2 * ipage] = wr_[2 * ipage] = ram[iblock]; rd_[2 * ipage + 1] = wr_[2 * ipage + 1] = ram[iblock] + 8192;
    } else { rd_[2 * ipage] = rd_[2 * ipage + 1] = high; wr_[2 * ipage] = wr_[2 * ipage + 1] = vapour; }
}
static void set_iobyte(uint8_t v) {
    iobyte = v;
    rd_[7] = wr_[7] = ram[0] + 8192; rd_[6] = wr_[6] = ram[0];
    if (v & 0x80) {                                     /* RELCPMH = 1: RAM everywhere */
        int iblock = 3 * (v & 15) + 1;
        if (v & 15) for (int p = 0; p <= 2; p++, iblock++) ram_page(p, iblock);
        else for (int p = 2; p >= 0; p--, iblock++) ram_page(p, iblock);
    } else {
        rd_[0] = os; wr_[0] = vapour;
        int r = (v >> 4) & 7;
        rd_[1] = r == 0 ? basic : r == 1 ? assem : high; wr_[1] = vapour;
        int iblock = 2 * (v & 15) + 1;
        for (int p = 2; p >= 1; p--, iblock++) ram_page(p, iblock);
    }
}
static uint8_t mem_rd(uint16_t a) { return rd_[a >> 13][a & 0x1FFF]; }
static void mem_wr(uint16_t a, uint8_t v) {
    if ((a >> 13) == 0 && !(iobyte & 0x80)) return;     /* the OS ROM area is read only in ROM mode (MEMU sets a ROM sub page here) */
    wr_[a >> 13][a & 0x1FFF] = v;
}

static uint8_t io_rd(uint16_t a) {
    switch (a & 0xFF) {
    case 1: return tms9929_read(vdp, 0);
    case 2: return tms9929_read(vdp, 1);
    case 8: case 9: case 10: case 11: return z80ctc_read(&ctc, a & 3);
    default: return 0xFF;
    }
}
static int sndwr; static bool io_active; static uint8_t io_data;
static void io_wr(uint16_t a, uint8_t v) {
    switch (a & 0xFF) {
    case 0: set_iobyte(v); break;
    case 1: tms9929_write(vdp, 0, v); break;
    case 2: tms9929_write(vdp, 1, v); break;
    case 6: sn76489_write(&snd, v); sndwr++; break;
    case 8: case 9: case 10: case 11: z80ctc_write(&ctc, a & 3, v); break;
    default: break;
    }
}

int main(int argc, char **argv) {
    double seconds = argc > 1 ? atof(argv[1]) : 3.0;
    const char *dir = argc > 2 ? argv[2] : "roms/mtx500";
    char p[256];
    snprintf(p, sizeof p, "%s/os.rom", dir); load(p, os);
    snprintf(p, sizeof p, "%s/basic.rom", dir); load(p, basic);
    snprintf(p, sizeof p, "%s/assem.rom", dir); load(p, assem);
    vdp = calloc(1, sizeof *vdp);
    memset(high, 0xFF, sizeof high);
    for (int i = 0; i < 4; i++) memset(ram[i], 0xFF, sizeof ram[i]);
    z80ctc_reset(&ctc); tms9929_reset(vdp); sn76489_reset(&snd);
    set_iobyte(0);
    uint64_t pins = z80_init(&cpu);
    pins = z80_reset(&cpu);
    uint8_t last = 0, prev = 0; bool vint_prev = true;
    double pix = 0; uint64_t cycles = 0, limit = (uint64_t)(seconds * 4000000.0);
    unsigned ints = 0, acks = 0;
    for (; cycles < limit; cycles++) {
      for (int edge = 0; edge < 2; edge++) {
        pins = (edge ? pins & ~Z80_CLK : pins | Z80_CLK);
        pins = z80_tick(&cpu, pins);
        if (pins & Z80_MREQ) {
            uint16_t a = Z80_GET_ADDR(pins);
            if (pins & Z80_RD) { uint8_t d = mem_rd(a); Z80_SET_DATA(pins, d);
                if (pins & Z80_M1) { prev = last; last = d; if (prev == 0xED && last == 0x4D) z80ctc_reti(&ctc); } }
            else if ((pins & Z80_WR) && edge == 0) mem_wr(a, Z80_GET_DATA(pins));
        }
        if ((pins & Z80_IORQ) && !(pins & Z80_MREQ)) {
            uint16_t a = Z80_GET_ADDR(pins);
            bool strobe = (pins & Z80_M1) || (pins & (Z80_RD | Z80_WR));
            if (strobe && !io_active) {
                io_active = true;
                if (pins & Z80_M1) { io_data = z80ctc_ack(&ctc); acks++; }
                else if (pins & Z80_RD) io_data = io_rd(a);
                else if (pins & Z80_WR) io_wr(a, Z80_GET_DATA(pins));
            }
            if (io_active && ((pins & Z80_M1) || (pins & Z80_RD))) Z80_SET_DATA(pins, io_data);
        } else io_active = false;
      }
        /* PHI-clocked chips */
        z80ctc_clk(&ctc); sn76489_tick(&snd);
        pix += 5343750.0 / 4000000.0;
        while (pix >= 1.0) { pix -= 1.0; tms9929_tick(vdp); }
        bool vint = !tms9929_int(vdp);                  /* /INT of the VDP, drives CTC channel 0's CLK/TRG */
        if (vint != vint_prev) { z80ctc_trg(&ctc, 0, vint); if (!vint) ints++; vint_prev = vint; }
        if (z80ctc_int(&ctc)) pins |= Z80_INT; else pins &= ~Z80_INT;
    }
    /* what is on the screen: Graphics I names, or text */
    unsigned nt = (vdp->reg[2] & 0x0F) << 10;
    int text = (vdp->reg[1] & 0x10) != 0, cols = text ? 40 : 32;
    printf("PC=%04X iobyte=%02X VDP regs:", cpu.pc, iobyte);
    for (int i = 0; i < 8; i++) printf(" %02X", vdp->reg[i]);
    printf("  vdp ints=%u cpu int acks=%u sound writes=%d\n", ints, acks, sndwr);
    for (int r = 0; r < 24; r++) {
        char line[64]; int n = 0, any = 0;
        for (int c = 0; c < cols; c++) { uint8_t ch = vdp->vram[nt + r * cols + c]; line[n++] = (ch >= 32 && ch < 127) ? (char)ch : (ch ? '?' : ' '); if (ch > 32) any = 1; }
        line[n] = 0;
        if (any) printf("|%s|\n", line);
    }
    free(vdp);
    return 0;
}
