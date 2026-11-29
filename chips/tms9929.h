#pragma once
/*#
    # tms9929.h

    Texas Instruments TMS9929A video display processor (the PAL version of the TMS9918A), as used on the Memotech MTX:
    16K of video RAM behind the chip, four display modes (Graphics I, Graphics II, Text, Multicolor), 32 sprites and the
    status register.  Written for this project from the public datasheet. No code from other emulators.

    CPU side: MODE = 0 is the data port, MODE = 1 the control port.
      data write: VRAM[address++] = byte.  data read: the read-ahead byte, then the next is fetched.
      control write, two bytes: the second byte with bit 7 set writes register (byte & 7) = first byte;
        otherwise it sets the VRAM address = first | (second & 0x3F) << 8, and with bit 6 clear starts a read-ahead.
      control read: the status register (F frame flag D7, 5S fifth sprite D6, C coincidence D5, fifth sprite number D4-D0);
        reading clears F, 5S and C and the control byte latch.
    /INT is low while the frame flag F is set and R1 bit 5 (IE) is set.
    Timing: pixel clock = crystal / 2 = 5.34375 MHz (10.6875 MHz crystal), 342 pixel clocks per line, 313 lines per frame (about 49.9 Hz).
    The visible lines are 0-191; F is set at the start of line 192.  Each visible line is drawn at its start from the state then.
#*/
#include <stdint.h>
#include <stdbool.h>

#define TMS_W 256
#define TMS_H 192
#define TMS_LINE_CLKS 342
#define TMS_LINES 313

typedef struct {
    uint8_t vram[16384];
    void *ctx;                          /* optional external video RAM: when vr/vw are set every access goes through them */
    uint8_t (*vr)(void *ctx, uint16_t addr);
    void (*vw)(void *ctx, uint16_t addr, uint8_t v);
    uint8_t reg[8];
    uint8_t status;
    uint16_t addr;
    uint8_t latch; bool latched;
    uint8_t ahead;
    int x, line;                        /* pixel clock within the line, line within the frame */
    uint8_t pix[TMS_H][TMS_W];          /* colour numbers 0-15, 0 shows the backdrop colour */
    uint8_t backdrop[TMS_H];            /* R7 low nibble at the start of each visible line */
    bool frame_done;                    /* set at the start of line 192, cleared by the user */
} tms9929_t;

#define TMS_VRD(t, a) ((t)->vr ? (t)->vr((t)->ctx, (uint16_t)((a) & 0x3FFF)) : (t)->vram[(a) & 0x3FFF])
#define TMS_VWR(t, a, v) do { if ((t)->vw) (t)->vw((t)->ctx, (uint16_t)((a) & 0x3FFF), (v)); else (t)->vram[(a) & 0x3FFF] = (v); } while (0)
void tms9929_reset(tms9929_t *t);
void tms9929_write(tms9929_t *t, int mode, uint8_t v);
uint8_t tms9929_read(tms9929_t *t, int mode);
void tms9929_tick(tms9929_t *t);                        /* one pixel clock */
bool tms9929_int(const tms9929_t *t);                   /* /INT asserted */
/* the 16 colours as 0xRRGGBB (transparent 0 is shown as black here) */
extern const uint32_t tms9929_palette[16];

#ifdef CHIPS_IMPL
const uint32_t tms9929_palette[16] = {
    0x000000, 0x000000, 0x21C842, 0x5EDC78, 0x5455ED, 0x7D76FC, 0xD4524D, 0x42EBF5,
    0xFC5554, 0xFF7978, 0xD4C154, 0xE6CE80, 0x21B03B, 0xC95BBA, 0xCCCCCC, 0xFFFFFF };

void tms9929_reset(tms9929_t *t) {
    for (int i = 0; i < 8; i++) t->reg[i] = 0;
    t->status = 0; t->addr = 0; t->latched = false; t->latch = 0; t->ahead = 0; t->x = 0; t->line = 0; t->frame_done = false;
}

void tms9929_write(tms9929_t *t, int mode, uint8_t v) {
    if (!mode) {
        TMS_VWR(t, t->addr, v); t->ahead = v; t->addr = (t->addr + 1) & 0x3FFF; t->latched = false;
        return;
    }
    if (!t->latched) { t->latch = v; t->latched = true; return; }
    t->latched = false;
    if (v & 0x80) t->reg[v & 7] = t->latch;
    else {
        t->addr = (uint16_t)(t->latch | ((v & 0x3F) << 8));
        if (!(v & 0x40)) { t->ahead = TMS_VRD(t, t->addr); t->addr = (t->addr + 1) & 0x3FFF; }
    }
}

uint8_t tms9929_read(tms9929_t *t, int mode) {
    if (!mode) {
        uint8_t r = t->ahead; t->ahead = TMS_VRD(t, t->addr); t->addr = (t->addr + 1) & 0x3FFF; t->latched = false;
        return r;
    }
    uint8_t s = t->status;
    t->status &= 0x1F;                  /* F, 5S, C are cleared; the sprite number stays */
    t->latched = false;
    return s;
}

bool tms9929_int(const tms9929_t *t) { return (t->status & 0x80) && (t->reg[1] & 0x20); }

static void tms_sprites(tms9929_t *t, int y, uint8_t *line) {
    uint16_t sat = (uint16_t)((t->reg[5] & 0x7F) << 7), spg = (uint16_t)((t->reg[6] & 7) << 11);
    int size = (t->reg[1] & 2) ? 16 : 8, mag = (t->reg[1] & 1) ? 2 : 1, h = size * mag;
    int found = 0, list[4];
    for (int n = 0; n < 32; n++) {
        int sy = TMS_VRD(t, sat + n * 4);
        if (sy == 0xD0) break;
        int top = (sy >= 0xE0 ? sy - 256 : sy) + 1, row = y - top;
        if (row < 0 || row >= h) continue;
        if (found == 4) { if (!(t->status & 0x40)) t->status = (uint8_t)((t->status & 0xA0) | 0x40 | n); break; }
        list[found++] = n;
    }
    uint8_t cov[256] = {0};
    for (int k = 0; k < found; k++) {
        int n = list[k], sy = TMS_VRD(t, sat + n * 4), sx = TMS_VRD(t, sat + n * 4 + 1), name = TMS_VRD(t, sat + n * 4 + 2), col = TMS_VRD(t, sat + n * 4 + 3);
        if (col & 0x80) sx -= 32;
        int row = (y - ((sy >= 0xE0 ? sy - 256 : sy) + 1)) / mag;
        if (size == 16) name &= 0xFC;
        for (int px = 0; px < h; px++) {
            int bx = px / mag, x = sx + px;
            if (x < 0 || x > 255) continue;
            uint8_t b;
            if (size == 8) b = TMS_VRD(t, spg + name * 8 + row);
            else b = TMS_VRD(t, spg + name * 8 + row + (bx >= 8 ? 16 : 0));
            int bit = size == 8 ? bx : (bx & 7);
            if (!((b >> (7 - bit)) & 1)) continue;
            if (cov[x]) t->status |= 0x20;
            else { cov[x] = 1; if (col & 15) line[x] = col & 15; }
        }
    }
}

static void tms_line(tms9929_t *t, int y) {
    uint8_t *line = t->pix[y];
    uint8_t fg = t->reg[7] >> 4, bg = t->reg[7] & 15;
    t->backdrop[y] = bg;
    for (int x = 0; x < TMS_W; x++) line[x] = 0;
    if (!(t->reg[1] & 0x40)) { for (int x = 0; x < TMS_W; x++) line[x] = 0; return; }      /* blanked: backdrop */
    uint16_t nt = (uint16_t)((t->reg[2] & 0x0F) << 10), ct = (uint16_t)(t->reg[3] << 6), pg = (uint16_t)((t->reg[4] & 7) << 11);
    bool m3 = (t->reg[0] & 2) != 0, m1 = (t->reg[1] & 0x10) != 0, m2 = (t->reg[1] & 8) != 0;
    int row = y >> 3, r = y & 7;
    if (m1) {                                                  /* text: 40 x 24, 6 pixels wide, colours from R7 */
        for (int c = 0; c < 40; c++) {
            uint8_t b = TMS_VRD(t, pg + TMS_VRD(t, nt + row * 40 + c) * 8 + r);
            for (int p = 0; p < 6; p++) line[8 + c * 6 + p] = ((b >> (7 - p)) & 1) ? fg : 0;
        }
        for (int x = 0; x < 8; x++) line[x] = 0;
        return;
    }
    if (m2) {                                                  /* multicolor: 64 x 48 blocks of 4 x 4 */
        for (int c = 0; c < 32; c++) {
            uint8_t name = TMS_VRD(t, nt + row * 32 + c);
            uint8_t b = TMS_VRD(t, pg + name * 8 + ((row & 3) * 2) + ((y >> 2) & 1));
            for (int p = 0; p < 8; p++) line[c * 8 + p] = (p < 4) ? (b >> 4) : (b & 15);
        }
    } else {
        for (int c = 0; c < 32; c++) {
            uint8_t name = TMS_VRD(t, nt + row * 32 + c), b, col;
            if (m3) {
                int third = row >> 3;
                uint16_t pmask = (uint16_t)(((t->reg[4] & 3) << 8) | 0xFF), cmask = (uint16_t)(((t->reg[3] & 0x7F) << 3) | 7);
                uint16_t idx = (uint16_t)(((third << 8) | name) & pmask), cidx = (uint16_t)(((third << 8) | name) & cmask);
                uint16_t pbase = (t->reg[4] & 4) ? 0x2000 : 0, cbase = (t->reg[3] & 0x80) ? 0x2000 : 0;
                b = TMS_VRD(t, pbase + idx * 8 + r); col = TMS_VRD(t, cbase + cidx * 8 + r);
            } else {
                b = TMS_VRD(t, pg + name * 8 + r); col = TMS_VRD(t, ct + (name >> 3));
            }
            for (int p = 0; p < 8; p++) line[c * 8 + p] = ((b >> (7 - p)) & 1) ? (col >> 4) : (col & 15);
        }
    }
    if (!m1) tms_sprites(t, y, line);
}

void tms9929_tick(tms9929_t *t) {
    if (t->x == 0 && t->line < TMS_H) tms_line(t, t->line);
    if (t->x == 0 && t->line == TMS_H) { t->status |= 0x80; t->frame_done = true; }
    if (++t->x >= TMS_LINE_CLKS) { t->x = 0; if (++t->line >= TMS_LINES) t->line = 0; }
}
#endif
