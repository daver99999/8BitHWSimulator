#define CHIPS_IMPL
#include "tms9929.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)
static void reg(tms9929_t *t, int r, int v) { tms9929_write(t, 1, (uint8_t)v); tms9929_write(t, 1, (uint8_t)(0x80 | r)); }
static void setaddr(tms9929_t *t, int a, bool write) { tms9929_write(t, 1, (uint8_t)(a & 255)); tms9929_write(t, 1, (uint8_t)(((a >> 8) & 0x3F) | (write ? 0x40 : 0))); }
static void run_frame(tms9929_t *t) { for (int i = 0; i < TMS_LINE_CLKS * TMS_LINES; i++) tms9929_tick(t); }
int main(void) {
    tms9929_t *t = calloc(1, sizeof *t); tms9929_reset(t);
    /* registers through the control port, VRAM write and read-back with auto increment */
    reg(t, 1, 0xE0); CHECK(t->reg[1] == 0xE0);
    setaddr(t, 0x1234, true);
    for (int i = 0; i < 5; i++) tms9929_write(t, 0, (uint8_t)(10 + i));
    CHECK(t->vram[0x1234] == 10 && t->vram[0x1238] == 14 && t->addr == 0x1239);
    setaddr(t, 0x1234, false);                                   /* read setup: the first read gives the first byte */
    CHECK(tms9929_read(t, 0) == 10 && tms9929_read(t, 0) == 11 && tms9929_read(t, 0) == 12);
    /* one frame: F is set at line 192, /INT follows IE, a status read clears F and releases /INT */
    tms9929_reset(t); reg(t, 1, 0xE0);
    CHECK(!tms9929_int(t));
    for (int i = 0; i < TMS_LINE_CLKS * 193; i++) tms9929_tick(t);
    CHECK(tms9929_int(t));
    uint8_t st = tms9929_read(t, 1); CHECK(st & 0x80); CHECK(!tms9929_int(t));
    /* with IE clear F still sets but /INT stays high */
    tms9929_reset(t); reg(t, 1, 0xC0); run_frame(t); CHECK(!tms9929_int(t) && (t->status & 0x80));
    /* the frame rate: 342 x 313 pixel clocks at 5.34375 MHz */
    CHECK(TMS_LINE_CLKS * TMS_LINES == 107046);
    /* Graphics I: pattern 1 = bit 7 and bit 0 set, colour group 0 = white on blue, name table at 0, pattern table at 0x800, colour table 0x2000 */
    tms9929_reset(t); memset(t->vram, 0, sizeof t->vram);
    reg(t, 0, 0); reg(t, 1, 0xC0); reg(t, 2, 0); reg(t, 3, 0x80); reg(t, 4, 1); reg(t, 7, 0x04);
    t->vram[0] = 1; t->vram[0x800 + 8] = 0x81; t->vram[0x2000] = 0xF4;
    run_frame(t);
    CHECK(t->pix[0][0] == 15 && t->pix[0][1] == 4 && t->pix[0][7] == 15);
    CHECK(t->backdrop[0] == 4);
    /* sprites: two overlapping 8x8 sprites set the coincidence flag; the fifth on a line sets 5S and its number */
    tms9929_reset(t); memset(t->vram, 0, sizeof t->vram);
    reg(t, 1, 0xC0); reg(t, 5, 0x20); reg(t, 6, 0x00); reg(t, 2, 0); reg(t, 3, 0); reg(t, 4, 1);
    for (int i = 0; i < 8; i++) t->vram[0x0000 + 8 * 1 + i] = 0xFF;     /* sprite pattern 1: solid (R6 = 0 -> pattern 0 at 0) */
    for (int i = 0; i < 8; i++) t->vram[1 * 8 + i] = 0xFF;
    uint16_t sat = 0x1000;
    reg(t, 5, sat >> 7);
    for (int n = 0; n < 5; n++) { t->vram[sat + n * 4] = 9; t->vram[sat + n * 4 + 1] = (uint8_t)(10 + n * 4); t->vram[sat + n * 4 + 2] = 1; t->vram[sat + n * 4 + 3] = 5; }
    t->vram[sat + 5 * 4] = 0xD0;
    for (int i = 0; i < TMS_LINE_CLKS * 12; i++) tms9929_tick(t);
    CHECK(t->status & 0x40); CHECK((t->status & 0x1F) == 4); CHECK(t->status & 0x20);
    CHECK(t->pix[10][10] == 5);
    printf(fails ? "tms9929: %d FAILED\n" : "tms9929: ok\n", fails);
    free(t);
    return fails != 0;
}
