#pragma once
/*#
    # sn76489.h

    Texas Instruments SN76489AN sound generator (three square wave channels and a noise channel), as used on the Memotech MTX.
    Written for this project from the public datasheet. No code from other emulators.

    Writes (the byte on D0-D7, /CE and /WE low; D0 is the most significant bit of the data in the chip's own numbering,
    here the byte is passed with bit 7 as the first bit of the datasheet, i.e. the bytes the program writes):
        1 cc 0 dddd  tone frequency, low 4 bits of channel cc (0-2)      1 cc 1 dddd  attenuation of channel cc (3 = noise), 15 = off
        0 x dddddd   the high 6 bits of the latched tone frequency
        1 11 0 0fnn  noise control: f 1 = white, 0 = periodic; nn 0-2 shift rate N/512, N/1024, N/2048, 3 = tone channel 2's output
    The tone counters step once per 16 input clocks and toggle at zero, so a tone is clock / (32 x N).  Attenuation is 2 dB per step.
    The noise register is 15 bits with feedback from bits 0 and 1 (white) or bit 0 (periodic), as in the SN76489AN.
#*/
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint16_t tone[3];           /* 10 bit periods */
    uint8_t atten[4];           /* 0..15 */
    uint8_t noise_ctl;          /* low 3 bits */
    uint8_t latch_ch; bool latch_vol;
    uint8_t div;                /* 0..15 */
    uint16_t cnt[3];
    bool out[3];
    uint16_t ncnt;
    uint16_t lfsr;              /* 15 bit */
    bool nout;
    bool ready;                 /* the RDY pin */
} sn76489_t;

void sn76489_reset(sn76489_t *s);
void sn76489_write(sn76489_t *s, uint8_t v);
void sn76489_tick(sn76489_t *s);                        /* one cycle of the input clock (MTX: PHI, 4 MHz) */
float sn76489_output(const sn76489_t *s);               /* mixed, 0..1 */

#ifdef CHIPS_IMPL
static const float sn_vol[16] = {                       /* 2 dB steps */
    1.0000f, 0.7943f, 0.6310f, 0.5012f, 0.3981f, 0.3162f, 0.2512f, 0.1995f, 0.1585f, 0.1259f, 0.1000f, 0.0794f, 0.0631f, 0.0501f, 0.0398f, 0.0f };

void sn76489_reset(sn76489_t *s) {
    for (int i = 0; i < 3; i++) { s->tone[i] = 0; s->cnt[i] = 0; s->out[i] = false; }
    for (int i = 0; i < 4; i++) s->atten[i] = 15;
    s->noise_ctl = 0; s->latch_ch = 0; s->latch_vol = false; s->div = 0; s->ncnt = 0; s->lfsr = 0x4000; s->nout = false; s->ready = true;
}

void sn76489_write(sn76489_t *s, uint8_t v) {
    if (v & 0x80) {
        s->latch_ch = (v >> 5) & 3; s->latch_vol = (v & 0x10) != 0;
        uint8_t d = v & 0x0F;
        if (s->latch_vol) s->atten[s->latch_ch] = d;
        else if (s->latch_ch == 3) { s->noise_ctl = d & 7; s->lfsr = 0x4000; }
        else s->tone[s->latch_ch] = (uint16_t)((s->tone[s->latch_ch] & 0x3F0) | d);
    } else {
        if (s->latch_vol) s->atten[s->latch_ch] = v & 0x0F;
        else if (s->latch_ch < 3) s->tone[s->latch_ch] = (uint16_t)((s->tone[s->latch_ch] & 0x00F) | ((v & 0x3F) << 4));
    }
}

static void sn_shift(sn76489_t *s) {
    bool fb = (s->noise_ctl & 4) ? ((s->lfsr ^ (s->lfsr >> 1)) & 1) : (s->lfsr & 1);
    s->lfsr = (uint16_t)((s->lfsr >> 1) | (fb << 14));
    s->nout = (s->lfsr & 1) != 0;
}

void sn76489_tick(sn76489_t *s) {
    if (++s->div < 16) return;
    s->div = 0;
    for (int i = 0; i < 3; i++) {
        if (s->cnt[i] > 0) --s->cnt[i];
        if (s->cnt[i] == 0) { s->cnt[i] = s->tone[i] ? s->tone[i] : 1; s->out[i] = !s->out[i]; if (i == 2 && (s->noise_ctl & 3) == 3 && s->out[2]) sn_shift(s); }
    }
    if ((s->noise_ctl & 3) != 3) {
        uint16_t per = (uint16_t)(32 << (s->noise_ctl & 3));   /* N/512, N/1024, N/2048 = 32, 64, 128 steps */
        if (++s->ncnt >= per) { s->ncnt = 0; sn_shift(s); }
    }
}

float sn76489_output(const sn76489_t *s) {
    float a = 0;
    for (int i = 0; i < 3; i++) a += (s->out[i] ? 1.0f : -1.0f) * sn_vol[s->atten[i]];
    a += (s->nout ? 1.0f : -1.0f) * sn_vol[s->atten[3]];
    return 0.5f + a / 8.0f;
}
#endif
