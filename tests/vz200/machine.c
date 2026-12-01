/* Headless check of the Laser 200 board with a SYNTHETIC test program in the ROM (not VTech's code; the real ROMs are not shipped):
 * it fills the video RAM ($7000-$71FF) with codes, writes the mode latch ($6800), reads the keyboard port ($68FE) into the user RAM ($7800).
 *   tests/vz200/machine.sh [frames] [out.ppm]
 * Env: VZ_REAL=1 boots the real ROMs of roms/laser200 instead (run from the repo root). VZ_FAULT="U7:removed U12.1:open" (fault specs as in the other tests), VZ_KEY="A" holds a key. */
#include "vz200.h"
#include "board.h"
#include "coco_chips.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

static const uint8_t prog[] = {
    0x31, 0xFF, 0x7F,           /* LD SP,$7FFF */
    0x21, 0x00, 0x70,           /* LD HL,$7000 */
    0x01, 0x00, 0x02,           /* LD BC,$0200 */
    0x7D, 0xE6, 0x3F, 0x77, 0x23, 0x0B, 0x78, 0xB1, 0x20, 0xF6,    /* fill: (HL)=L&$3F ... until BC=0 */
    0xAF, 0x32, 0x00, 0x68,     /* XOR A; LD ($6800),A */
    0x3A, 0xFE, 0x68,           /* LD A,($68FE) */
    0x32, 0x00, 0x78,           /* LD ($7800),A */
    0x18, 0xFE,                 /* JR $ */
};

int main(int argc, char **argv) {
    int frames = argc > 1 ? atoi(argv[1]) : 10;
    if (!getenv("VZ_REAL")) {
    mkdir("/tmp/vzt", 0777); mkdir("/tmp/vzt/roms", 0777); mkdir("/tmp/vzt/roms/laser200", 0777);
    uint8_t rom[16384]; memset(rom, 0xFF, sizeof(rom)); memcpy(rom, prog, sizeof(prog));
    FILE *f = fopen("/tmp/vzt/roms/laser200/vtechv12U9.bin", "wb"); fwrite(rom, 1, 8192, f); fclose(f);
    f = fopen("/tmp/vzt/roms/laser200/vtechv12u10.bin", "wb"); fwrite(rom + 8192, 1, 8192, f); fclose(f);
    if (chdir("/tmp/vzt")) return 1;
    }
    board_t *b = board_create(&machine_vz200);
    board_power_on(b);
    const char *fault = getenv("VZ_FAULT"), *key = getenv("VZ_KEY");
    if (fault && !board_apply_fault_spec(b, fault)) { printf("bad fault spec: %s\n", fault); return 1; }
    if (key) b->m->key_down(b, key[0]);
    char buf[200];
    printf("status: %s\n", b->m->cpu_status(b));
    const char *type = getenv("VZ_TYPE");      /* typed from frame 100, a key every 6 frames, "\n" = RETURN */
    for (int i = 0; i < frames; i++) {
        if (type && i >= 100) {
            int n = (i - 100) / 6, ph = (i - 100) % 6, len = (int)strlen(type);
            if (n >= 1 && n <= len && ph == 0) { int c = type[n - 1] == '\n' ? 13 : type[n - 1]; b->m->key_up(b, b->m->host_char(c)); }
            if (n < len && ph == 0) { int c = type[n] == '\n' ? 13 : type[n]; b->m->key_down(b, b->m->host_char(c)); }
        }
        b->m->run(b, VZ_CYCLES_PER_FRAME);
        b->m->frame_update(b, 20000);
        if (i == frames - 1 || frames <= 5) { b->m->cpu_regs(b, buf, sizeof(buf)); printf("frame %d: %s\n", i + 1, buf); }
    }
    vz200_t *z = VZ(b);
    const uint8_t *ur = (const uint8_t *)b->sim.parts[z->p_ram].state;
    printf("user RAM $7800 = %02X (keyboard port read; D0-D5 high with no key)\n", ur[0]);
    if (getenv("VZ_DUMP")) {
        const uint8_t *vr = (const uint8_t *)b->sim.parts[z->p_vram].state;
        for (int i = 0; i < 64; i++) printf("%02X%s", vr[i], (i & 15) == 15 ? "\n" : " ");
    }
    b->m->print_text(b);
    if (argc > 2) {
        static uint32_t img[COCO_FB_W * COCO_FB_H];
        b->m->monitor(b, img);
        FILE *fp = fopen(argv[2], "wb");
        fprintf(fp, "P6\n%d %d\n255\n", COCO_FB_W, COCO_FB_H);
        for (int i = 0; i < COCO_FB_W * COCO_FB_H; i++) { uint32_t c = img[i]; fputc(c & 255, fp); fputc((c >> 8) & 255, fp); fputc((c >> 16) & 255, fp); }
        fclose(fp);
    }
    return 0;
}
