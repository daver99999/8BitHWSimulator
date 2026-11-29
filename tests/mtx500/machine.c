/* Headless check of the MTX500 board: power on, run frames, print the Z80, the screen text and write the picture as a PPM.
 *   tests/mtx500/machine.sh [frames] [out.ppm] */
#include "mtx500.h"
#include "board.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv) {
    int frames = argc > 1 ? atoi(argv[1]) : 10;
    board_t *b = board_create(&machine_mtx500);
    board_power_on(b);
    const char *fault = getenv("MTX_FAULT"), *type = getenv("MTX_TYPE");     /* MTX_FAULT="U9H:removed U1E.5:open", MTX_TYPE="print 6*7" typed after frame 150 */
    if (fault && !board_apply_fault_spec(b, fault)) { printf("bad fault spec: %s\n", fault); return 1; }
    char buf[200];
    printf("status: %s\n", b->m->cpu_status(b));
    for (int f = 0; f < frames; f++) {
        if (type && f >= 150) {
            int n = (f - 150) / 6, ph = (f - 150) % 6, len = (int)strlen(type);
            if (n <= len && ph == 0 && n > 0) b->m->key_up(b, n - 1 < len ? type[n - 1] == '\n' ? 0x0D : type[n - 1] : 0);
            if (n < len && ph == 0) b->m->key_down(b, type[n] == '\n' ? 0x0D : type[n]);
        }
        b->m->run(b, MTX_CYCLES_PER_FRAME);
        b->m->frame_update(b, 20000);
        if (f % 25 == 24 || f == frames - 1 || frames <= 10) { b->m->cpu_regs(b, buf, sizeof(buf)); printf("frame %d: %s\n", f + 1, buf); }
    }
    b->m->print_text(b);
    if (argc > 2) {
        static uint32_t img[MTX_SCREEN_W * MTX_SCREEN_H];
        b->m->monitor(b, img);
        FILE *fp = fopen(argv[2], "wb");
        fprintf(fp, "P6\n%d %d\n255\n", MTX_SCREEN_W, MTX_SCREEN_H);
        for (int i = 0; i < MTX_SCREEN_W * MTX_SCREEN_H; i++) { uint32_t c = img[i]; fputc(c & 255, fp); fputc((c >> 8) & 255, fp); fputc((c >> 16) & 255, fp); }
        fclose(fp);
    }
    return 0;
}
