#pragma once
/*#
    # z80ctc.h

    Zilog Z80 CTC (counter / timer circuit), four channels, as used on the Memotech MTX.
    Written for this project from the Z80 CTC datasheet. No code from other emulators.

    Control word (write with bit 0 = 1):
        D7 interrupt enable      D6 0 timer, 1 counter     D5 prescaler 0 = 16, 1 = 256 (timer only)
        D4 edge: 1 rising, 0 falling (CLK/TRG pin)         D3 timer trigger: 0 automatic, 1 on the CLK/TRG edge
        D2 a time constant follows                         D1 software reset                D0 = 1
    A byte with bit 0 = 0 written to channel 0 is the interrupt vector (bits 7-3); the channel number is put in bits 2-1 when
    the vector is read at interrupt acknowledge.  A time constant of 0 means 256.
    Timer: the prescaler divides the PHI clock by 16 or 256 and the down counter counts the prescaler output; at zero ZC/TO
    pulses (channels 0-2 only; channel 3 has no ZC/TO pin) and the interrupt is requested if enabled; the counter reloads.
    Counter: the down counter counts CLK/TRG edges.
    Automatic timer start happens two PHI cycles after the time constant is loaded.
    Interrupts: channel 0 has the highest priority; a channel in service blocks lower ones until RETI.
#*/
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint8_t ctrl[4];
    uint8_t tc[4];
    uint8_t cnt[4];             /* the down counter */
    uint16_t pre[4];            /* prescaler counter */
    bool running[4];
    bool wait_tc[4];            /* a time constant is expected next */
    bool wait_trg[4];           /* timer waiting for its trigger edge */
    uint8_t start_delay[4];     /* PHI cycles left before an automatic start */
    bool trg_level[4];
    bool zc[4];
    bool int_req[4], int_srv[4];
    uint8_t vec;
} z80ctc_t;

void z80ctc_reset(z80ctc_t *c);
void z80ctc_write(z80ctc_t *c, int ch, uint8_t v);
uint8_t z80ctc_read(const z80ctc_t *c, int ch);        /* the current down counter */
void z80ctc_clk(z80ctc_t *c);                           /* one PHI cycle */
void z80ctc_trg(z80ctc_t *c, int ch, bool level);       /* the CLK/TRG pin of a channel */
bool z80ctc_zc(const z80ctc_t *c, int ch);              /* the ZC/TO pin */
bool z80ctc_int(const z80ctc_t *c);                     /* /INT is asserted */
uint8_t z80ctc_ack(z80ctc_t *c);                        /* interrupt acknowledge: the vector, channel goes in service */
void z80ctc_reti(z80ctc_t *c);                          /* RETI seen: the highest channel in service is released */

#ifdef CHIPS_IMPL
void z80ctc_reset(z80ctc_t *c) {
    for (int i = 0; i < 4; i++) {
        c->ctrl[i] = 0x03;      /* software reset + control word: stopped, waiting for a control word */
        c->tc[i] = 0; c->cnt[i] = 0; c->pre[i] = 0; c->running[i] = false; c->wait_tc[i] = false; c->wait_trg[i] = false;
        c->start_delay[i] = 0; c->trg_level[i] = false; c->zc[i] = false; c->int_req[i] = false; c->int_srv[i] = false;
    }
    c->vec = 0;
}

static void ctc_reload(z80ctc_t *c, int ch) { c->cnt[ch] = c->tc[ch]; c->pre[ch] = 0; }

static void ctc_expire(z80ctc_t *c, int ch) {
    if (ch < 3) c->zc[ch] = true;
    if (c->ctrl[ch] & 0x80) c->int_req[ch] = true;
    ctc_reload(c, ch);
}

void z80ctc_write(z80ctc_t *c, int ch, uint8_t v) {
    ch &= 3;
    if (c->wait_tc[ch]) {
        c->tc[ch] = v; c->wait_tc[ch] = false;
        ctc_reload(c, ch);
        if (!(c->ctrl[ch] & 0x40)) {                        /* timer */
            if (c->ctrl[ch] & 0x08) { c->wait_trg[ch] = true; c->running[ch] = false; }
            else { c->start_delay[ch] = 2; c->running[ch] = false; }
        } else c->running[ch] = true;                        /* counter */
        return;
    }
    if (v & 1) {
        c->ctrl[ch] = v;
        if (v & 2) { c->running[ch] = false; c->wait_trg[ch] = false; c->start_delay[ch] = 0; }
        if (v & 4) c->wait_tc[ch] = true;
        if (!(v & 0x80)) c->int_req[ch] = false;
    } else if (ch == 0) {
        c->vec = v & 0xF8;
    }
}

uint8_t z80ctc_read(const z80ctc_t *c, int ch) { return c->cnt[ch & 3]; }

void z80ctc_clk(z80ctc_t *c) {
    for (int ch = 0; ch < 4; ch++) {
        if (ch < 3) c->zc[ch] = c->zc[ch] && (c->ctrl[ch] & 0x40);     /* a timer's ZC pulse lasts one PHI cycle */
        if (c->start_delay[ch] && --c->start_delay[ch] == 0) c->running[ch] = true;
        if (!c->running[ch] || (c->ctrl[ch] & 0x40)) continue;
        uint16_t lim = (c->ctrl[ch] & 0x20) ? 256 : 16;
        if (++c->pre[ch] >= lim) {
            c->pre[ch] = 0;
            if (c->cnt[ch] == 0) c->cnt[ch] = 255; else --c->cnt[ch];
            if (c->cnt[ch] == 0) ctc_expire(c, ch);
        }
    }
}

void z80ctc_trg(z80ctc_t *c, int ch, bool level) {
    ch &= 3;
    bool want = (c->ctrl[ch] & 0x10) != 0;                  /* 1: rising edge */
    bool edge = (level != c->trg_level[ch]) && (level == want);
    c->trg_level[ch] = level;
    if (!edge) return;
    if (ch < 3 && (c->ctrl[ch] & 0x40)) c->zc[ch] = false;
    if (c->ctrl[ch] & 0x40) {                                /* counter mode */
        if (!c->running[ch]) return;
        if (c->cnt[ch] == 0) c->cnt[ch] = 255; else --c->cnt[ch];
        if (c->cnt[ch] == 0) ctc_expire(c, ch);
    } else if (c->wait_trg[ch]) {                            /* timer trigger */
        c->wait_trg[ch] = false; c->running[ch] = true; c->pre[ch] = 0;
    }
}

bool z80ctc_zc(const z80ctc_t *c, int ch) { return ch < 3 ? c->zc[ch] : false; }

static int ctc_pending(const z80ctc_t *c) {
    for (int i = 0; i < 4; i++) {
        if (c->int_srv[i]) return -1;                        /* a higher or equal channel is in service */
        if (c->int_req[i]) return i;
    }
    return -1;
}
bool z80ctc_int(const z80ctc_t *c) { return ctc_pending(c) >= 0; }

uint8_t z80ctc_ack(z80ctc_t *c) {
    int i = ctc_pending(c);
    if (i < 0) return 0xFF;
    c->int_req[i] = false; c->int_srv[i] = true;
    return (uint8_t)(c->vec | (i << 1));
}
void z80ctc_reti(z80ctc_t *c) {
    for (int i = 0; i < 4; i++) if (c->int_srv[i]) { c->int_srv[i] = false; return; }
}
#endif
