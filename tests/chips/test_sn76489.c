#define CHIPS_IMPL
#include "sn76489.h"
#include <stdio.h>
#include <math.h>
static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)
static int edges(sn76489_t *s, int n, bool ch0) {
    int e = 0; bool prev = s->out[0];
    for (int i = 0; i < n; i++) { sn76489_tick(s); bool v = ch0 ? s->out[0] : s->nout; if (v != prev) e++; prev = v; }
    return e;
}
int main(void) {
    sn76489_t s; sn76489_reset(&s);
    /* tone 0, N = 100 (0x064): high bits first write 0x80|low nibble, then 0x06 */
    sn76489_write(&s, 0x84); sn76489_write(&s, 0x06);
    CHECK(s.tone[0] == 100);
    sn76489_write(&s, 0x90);                                     /* attenuation 0 on channel 0 */
    CHECK(s.atten[0] == 0);
    /* f = clock / (32 N): 3.2e6 clocks at N = 100 is 1000 cycles = 2000 edges */
    int e = edges(&s, 3200000, true);
    CHECK(e >= 1998 && e <= 2002);
    /* attenuation: 15 is off, each step is -2 dB */
    sn76489_write(&s, 0x9F); CHECK(s.atten[0] == 15);
    CHECK(fabsf(sn76489_output(&s) - 0.5f) < 0.3f);
    /* second byte after an attenuation latch changes the attenuation, not the tone */
    sn76489_write(&s, 0x93); sn76489_write(&s, 0x05); CHECK(s.atten[0] == 5 && s.tone[0] == 100);
    /* noise: white, rate 0 = N/512: 16 steps x 16 clocks per shift: 512 clocks per shift */
    sn76489_reset(&s); sn76489_write(&s, 0xE4); sn76489_write(&s, 0xFF);
    CHECK(s.noise_ctl == 4);
    int shifts = 0; uint16_t prev = s.lfsr;
    for (int i = 0; i < 512 * 100; i++) { sn76489_tick(&s); if (s.lfsr != prev) { shifts++; prev = s.lfsr; } }
    CHECK(shifts == 100);
    /* a noise write resets the register */
    CHECK(s.lfsr != 0x4000); sn76489_write(&s, 0xE4); CHECK(s.lfsr == 0x4000);
    printf(fails ? "sn76489: %d FAILED\n" : "sn76489: ok\n", fails);
    return fails != 0;
}
