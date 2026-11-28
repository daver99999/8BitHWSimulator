#define CHIPS_IMPL
#include "z80ctc.h"
#include <stdio.h>
static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)

/* PHI cycles between two ZC pulses of a channel */
static int period(z80ctc_t *c, int ch, int max) {
    int first = -1, second = -1; bool prev = false;
    for (int i = 0; i < max; i++) {
        z80ctc_clk(c); bool z = z80ctc_zc(c, ch);
        if (z && !prev) { if (first < 0) first = i; else { second = i; break; } }
        prev = z;
    }
    return second < 0 ? -1 : second - first;
}
int main(void) {
    z80ctc_t c; z80ctc_reset(&c);
    /* timer, prescaler 16, time constant 10, automatic start: ZC every 160 PHI cycles */
    z80ctc_write(&c, 1, 0x05); z80ctc_write(&c, 1, 10);
    CHECK(period(&c, 1, 2000) == 160);
    /* prescaler 256, time constant 0 = 256: every 65536 cycles */
    z80ctc_reset(&c); z80ctc_write(&c, 2, 0x25); z80ctc_write(&c, 2, 0);
    CHECK(period(&c, 2, 200000) == 65536);
    /* counter mode, time constant 3: ZC on every third rising edge */
    z80ctc_reset(&c); z80ctc_write(&c, 0, 0x55); z80ctc_write(&c, 0, 3);
    int pulses = 0;
    for (int i = 0; i < 9; i++) { z80ctc_trg(&c, 0, true); if (z80ctc_zc(&c, 0)) pulses++; z80ctc_trg(&c, 0, false); }
    CHECK(pulses == 3);
    /* the counter shows what is left */
    z80ctc_reset(&c); z80ctc_write(&c, 0, 0x55); z80ctc_write(&c, 0, 5);
    z80ctc_trg(&c, 0, true); z80ctc_trg(&c, 0, false); z80ctc_trg(&c, 0, true);
    CHECK(z80ctc_read(&c, 0) == 3);
    /* timer triggered by an edge does not run until the edge comes */
    z80ctc_reset(&c); z80ctc_write(&c, 1, 0x0D); z80ctc_write(&c, 1, 4);
    for (int i = 0; i < 100; i++) z80ctc_clk(&c);
    CHECK(z80ctc_read(&c, 1) == 4);
    z80ctc_trg(&c, 1, false); z80ctc_trg(&c, 1, true);       /* D4=0 here: falling edge starts it */
    z80ctc_trg(&c, 1, false);
    for (int i = 0; i < 100; i++) z80ctc_clk(&c);
    CHECK(z80ctc_read(&c, 1) < 4);
    /* interrupts: vector 0x20, channel 1 and channel 3 pending, channel 1 wins; channel 3 waits for RETI */
    z80ctc_reset(&c); z80ctc_write(&c, 0, 0x20);
    z80ctc_write(&c, 1, 0x85); z80ctc_write(&c, 1, 1);
    z80ctc_write(&c, 3, 0x85); z80ctc_write(&c, 3, 1);
    for (int i = 0; i < 40; i++) z80ctc_clk(&c);
    CHECK(z80ctc_int(&c));
    CHECK(z80ctc_ack(&c) == 0x22);
    CHECK(!z80ctc_int(&c));                                  /* 1 is in service: 3 is blocked */
    z80ctc_reti(&c);
    CHECK(z80ctc_int(&c));
    CHECK(z80ctc_ack(&c) == 0x26);
    /* a software reset stops the channel */
    z80ctc_reset(&c); z80ctc_write(&c, 1, 0x05); z80ctc_write(&c, 1, 10);
    z80ctc_write(&c, 1, 0x03);
    int z = 0; for (int i = 0; i < 1000; i++) { z80ctc_clk(&c); z += z80ctc_zc(&c, 1); }
    CHECK(z == 0);
    printf(fails ? "z80ctc: %d FAILED\n" : "z80ctc: ok\n", fails);
    return fails != 0;
}
