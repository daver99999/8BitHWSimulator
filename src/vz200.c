/* vz200.c - the VTech Laser 200 (PAL) / Dick Smith VZ200 computer board.
 *
 * HOW TIME MOVES
 * One simulator cycle is one period of the 3.579545 MHz crystal Y900, two steps (half periods) each. The oscillator (gates of the 74LS04 U13 with
 * Y900 in their feedback) is not simulated as a circuit: the machine puts the crystal's level on the node gate 4 drives (U13 pin 8) and the
 * other gates buffer it into CLK (the Z80, the 74LS00 U904 that makes the 6847's clock). The Z80 runs at the crystal rate.
 *
 * WHAT IS MODELED: Z80, the 6847 (it makes its own addresses for the video RAM U7; /MS from the 74LS139 U3 lets the CPU have the bus), the video RAM U7
 * and the user RAM U102, the two ROMs, the 74LS139/32 address decoding, the 74LS174 mode latch, the 74LS244/245 buffers, the keyboard matrix (the
 * address lines A0-A7 through the diodes D901-D908 to KR0-KR7, six KD lines back through the 74LS244 U12).
 * NOT modeled: the PAL encoder daughter board and its 74LS123 U907 and TBA520 U908 (the pins float), the analog parts, the RF modulator, the sound level, tape.
 * The 6847's fetch timing is the MC-10 model's, whose chip is the same; it is not yet checked against this board's gated video clock.
 * The purpose is to troubleshoot the board, not to load programs. */
#include "vz200.h"
#include "coco_chips.h"
#include "sokol/sokol_app.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define VZ_RES_STEPS 200000         /* about 28 ms of the crystal, in half periods */

/* ------------------------------------------------------------------------ */
/* Z80 (U4)                                                                  */
/* ------------------------------------------------------------------------ */

static const int cz_addr_pins[16] = { 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 1, 2, 3, 4, 5 };
static const int cz_data_pins[8] = { 14, 15, 12, 8, 7, 9, 10, 13 };
enum { Z_CLK = 6, Z_INT = 16, Z_NMI = 17, Z_HALT = 18, Z_MREQ = 19, Z_IORQ = 20, Z_RD = 21, Z_WR = 22,
       Z_BUSAK = 23, Z_WAIT = 24, Z_BUSRQ = 25, Z_RESET = 26, Z_M1 = 27, Z_RFSH = 28 };

static void cz_eval(sim_t *s, part_t *p) {
    vz200_t *z = VZ(p->user);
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
static const part_type_t PT_VZ_Z80 = { "Z80A",
    "A11:O A12:O A13:O A14:O A15:O CLK:m D4:B D3:B D5:B D6:B VCC:P D2:B D7:B D0:B D1:B /INT:m /NMI:m "
    "/HALT:O /MREQ:O /IORQ:O /RD:O /WR:O /BUSAK:O /WAIT:m /BUSRQ:m /RESET:m /M1:O /RFSH:O GND:P A0:O "
    "A1:O A2:O A3:O A4:O A5:O A6:O A7:O A8:O A9:O A10:O", cz_eval, 0, 0, 0, TECH_NMOS };

static void cz_edge(board_t *b, int clk) {
    vz200_t *z = VZ(b);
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
/* 74LS04 with the crystal (U13): gate 4 (pin 9 in, pin 8 out) is the crystal's driver, the machine's level                  */
/* ------------------------------------------------------------------------ */

static void s04_eval(sim_t *s, part_t *p) {
    vz200_t *z = VZ(p->user);
    static const int g[6][2] = { {1, 2}, {3, 4}, {5, 6}, {9, 8}, {11, 10}, {13, 12} };
    for (int i = 0; i < 6; i++) if (i != 3) pin_out(s, p, g[i][1], DRV_BIT(!pin_in(s, p, g[i][0])));
    pin_out(s, p, 8, DRV_BIT(z->xtal));
}
static const part_type_t PT_VZ_04 = { "74LS04",
    "1A:T 1Y:O 2A:T 2Y:O 3A:T 3Y:O GND:P 4Y:O 4A:T 5Y:O 5A:T 6Y:O 6A:T VCC:P", s04_eval, 0, 0, 0, TECH_TTL };

/* ------------------------------------------------------------------------ */
/* 74LS21 dual 4-input AND (U903): inputs 1 2 4 5 -> 6, 9 10 12 13 -> 8                                      */
/* ------------------------------------------------------------------------ */

static void ls21_eval(sim_t *s, part_t *p) {
    pin_out(s, p, 6, DRV_BIT(pin_in(s, p, 1) & pin_in(s, p, 2) & pin_in(s, p, 4) & pin_in(s, p, 5)));
    pin_out(s, p, 8, DRV_BIT(pin_in(s, p, 9) & pin_in(s, p, 10) & pin_in(s, p, 12) & pin_in(s, p, 13)));
}
static const part_type_t PT_VZ_21 = { "74LS21",
    "1A:T 1B:T NC:m 1C:T 1D:T 1Y:O GND:P 2Y:O 2A:T 2B:T NC:m 2C:T 2D:T VCC:P", ls21_eval, 0, 0, 0, TECH_TTL };

/* ------------------------------------------------------------------------ */
/* ROMs U9 and U10: 8K 2364 mask ROMs (24 pins: the photo; the board is laid out for 28-pin 2764s and VTech remapped it with bodge wires).
 * /CE pin 20 (from the 74LS139: /ROM0 for U9, /ROM1 for U10); no output enable pin, so the chip drives the bus whenever it is selected. */

static const int rom_addr_pins[13] = { 8, 7, 6, 5, 4, 3, 2, 1, 23, 22, 19, 18, 21 };       /* A0..A12 */
static const int rom_data_pins[8] = { 9, 10, 11, 13, 14, 15, 16, 17 };
static void rom_eval_n(sim_t *s, part_t *p, const uint8_t *data) {
    bool selected = !pin_in(s, p, 20);
    unsigned a = selected ? part_read_bus(s, p, rom_addr_pins, 13) : 0;
    part_drive_bus(s, p, rom_data_pins, 8, data ? data[a] : 0xFF, selected);
}
static void rom0_eval(sim_t *s, part_t *p) { rom_eval_n(s, p, VZ(p->user)->rom); }
static void rom1_eval(sim_t *s, part_t *p) { rom_eval_n(s, p, VZ(p->user)->rom + 8192); }
#define VZ_ROM_PINS "A7:M A6:M A5:M A4:M A3:M A2:M A1:M A0:M D0:O D1:O D2:O GND:P D3:O D4:O D5:O D6:O D7:O " \
                    "A11:M A10:M /CE:M A12:M A9:M A8:M VCC:P"
static const part_type_t PT_VZ_ROM0 = { "2364 ROM", VZ_ROM_PINS, rom0_eval, 0, 0, 0, TECH_NMOS };
static const part_type_t PT_VZ_ROM1 = { "2364 ROM", VZ_ROM_PINS, rom1_eval, 0, 0, 0, TECH_NMOS };

/* ROMs: roms/laser200/vtechv12U9.bin (U9, 8192 bytes) and vtechv12u10.bin (U10, 8192 bytes), VTech's V1.2 BASIC; not shipped */
static bool vz_load(const char *name, uint8_t *dst, size_t n) {
    static const char *const dirs[] = { "roms/laser200", "roms", "." };
    for (size_t d = 0; d < sizeof(dirs) / sizeof(dirs[0]); d++) {
        char path[1024];
        snprintf(path, sizeof(path), "%s/%s", dirs[d], name);
        FILE *f = fopen(path, "rb");
        if (!f) continue;
        uint8_t buf[16385];
        size_t got = fread(buf, 1, sizeof(buf), f);
        fclose(f);
        if (got == n) { memcpy(dst, buf, n); return true; }
    }
    return false;
}
static void vz_find_roms(board_t *b) {
    vz200_t *z = VZ(b);
    memset(z->rom, 0xFF, sizeof(z->rom));
    z->rom_ok = vz_load("vtechv12U9.bin", z->rom, 8192) && vz_load("vtechv12u10.bin", z->rom + 8192, 8192);
}

/* ------------------------------------------------------------------------ */
/* The board                                                                 */
/* ------------------------------------------------------------------------ */

static const part_def_t vz_part_defs[] = {
    { "U1", &PT_74LS174, "74LS174", ROLE_GLUE, NULL, "74LS174 mode latch: D0-D5 at a write to $6800-$6FFF: speaker, A/G, GM, CSS" },
    { "U2", &PT_74LS32, "74LS32", ROLE_GLUE, NULL, "74LS32 OR gates: /RD, /WR and the address decode terms" },
    { "U3", &PT_74LS139, "74LS139", ROLE_GLUE, NULL, "74LS139 decoder: ROM selects, the $6800 I/O page, the video RAM /MS and the user RAM select" },
    { "U4", &PT_VZ_Z80, "CPU", ROLE_CHIP, NULL, "Z80A CPU, 3.58 MHz" },
    { "U7", &PT_6116, "VRAM", ROLE_VRAM, NULL, "HM6116P-4, 2K video RAM: the 6847's screen memory ($7000-$77FF for the CPU)" },
    { "U9", &PT_VZ_ROM0, "ROM", ROLE_ROM, NULL, "BASIC ROM, first 8K ($0000-$1FFF)" },
    { "U10", &PT_VZ_ROM1, "ROM", ROLE_ROM, NULL, "BASIC ROM, second 8K ($2000-$3FFF)" },
    { "U12", &PT_74LS244, "74LS244", ROLE_GLUE, NULL, "74LS244 keyboard buffer: KD0-KD5 onto D0-D5 on a read of $6800-$6FFF" },
    { "U13", &PT_VZ_04, "74LS04", ROLE_GLUE, NULL, "74LS04: the crystal oscillator, the power-on reset and the buffers of CLK and /RESET" },
    { "U14", &PT_74LS245, "74LS245", ROLE_GLUE, NULL, "74LS245 buffer between the CPU data bus and the video RAM bus" },
    { "U15", &PT_6847_MC10, "6847", ROLE_CHIP, NULL, "MC6847 video display generator (makes its own addresses, character ROM inside)" },
    { "U102", &PT_6116, "RAM", ROLE_RAM, NULL, "TMM2016P-2, 2K user RAM ($7800-$7FFF); the 6K daughter board's other chips are not fitted" },
    { "U901", &PT_74LS390, "74LS390", ROLE_GLUE, NULL, "74LS390 dividers of the PAL timing (/FS and the video clock)" },
    { "U902", &PT_74LS393, "74LS393", ROLE_GLUE, NULL, "74LS393 counter of the PAL line timing" },
    { "U903", &PT_VZ_21, "74LS21", ROLE_GLUE, NULL, "74LS21 4-input AND gates of the PAL timing" },
    { "U904", &PT_74LS00, "74LS00", ROLE_GLUE, NULL, "74LS00: gates the 6847's clock" },
    { "U905", &PT_74LS86, "74LS86", ROLE_GLUE, NULL, "74LS86 exclusive OR gates of the PAL timing" },
    { "U906", &PT_74LS390, "74LS390", ROLE_GLUE, NULL, "74LS390 dividers of the PAL timing" },
};

static const conn_def_t vz_conn_defs[] = {
    { "J903", "KEYBOARD", "1=KR2 2=KR1 3=KR0 4=KR3 5=KR4 6=KR7 7=KR6 8=KR5 9=KD5 10=KD0 11=KD3 12=KD1 13=KD4 14=KD2 15=PWR_LED" },
    { "P1", "I/O EXPANSION", "4=+5V 14=WR 19=+5V 25=RD 9=D0 24=D1 8=D2 6=D3 21=D4 22=D5 7=D6 23=D7" },
    { "P2", "MEMORY EXPANSION", "2=RESET 19=RD 21=+5V 29=CLK 40=MREQ 41=WR 43=+9V" },
};

static int vz_rail_of(const char *name) {
    if (!strcmp(name, "GND")) return RAIL_GND;
    if (!strcmp(name, "+5V")) return RAIL_VCC;
    return RAIL_NONE;
}
static int vz_kind_of(const char *ref) {
    if (ref[0] == 'U' && ref[1] >= '0' && ref[1] <= '9') return PART_IC;
    if (ref[0] == 'R' && ref[1] >= '0' && ref[1] <= '9') return PART_RESISTOR;
    if ((ref[0] == 'J' || ref[0] == 'P') && ref[1] >= '0' && ref[1] <= '9') return PART_CONNECTOR;
    return PART_OTHER;
}

static part_t *vz_find(board_t *b, const char *ref) {
    int i = sim_find_part(&b->sim, ref);
    return i >= 0 ? &b->sim.parts[i] : NULL;
}
static int vz_pin_of(board_t *b, const char *ref, int number) {
    part_t *p = vz_find(b, ref);
    return p ? part_pin(p, number) : -1;
}
static void vz_make_diode(board_t *b, const char *ref) {
    part_t *p = vz_find(b, ref);
    if (!p || part_pin(p, 1) < 0 || part_pin(p, 2) < 0) return;
    resistor_state_t *st = p->state;
    if (!st) { st = calloc(1, sizeof(*st)); p->state = st; p->state_size = sizeof(*st); }
    p->kind = PART_RESISTOR;
    st->nel = 1;
    st->el[0] = (element_t){ part_pin(p, 2), part_pin(p, 1), EL_ANALOG };      /* KiCad's diode: pin 1 is the cathode (on the address line), pin 2 the anode (the KR line) */
    element_set_type(&b->sim, p, 0, EL_DIODE);
}

/* The keyboard matrix (the VZ200 technical documentation; not yet checked on a board). Row = the address line that is low (KR0 = A0 ... KR7 = A7), columns
 * D5..D0 as listed. */
static const char *const vz_keys[8][6] = {      /* [row][KD0..KD5] */
    { "T", "W", "",     "E", "Q", "R" },
    { "G", "S", "CTRL", "D", "A", "F" },
    { "B", "X", "SHIFT", "C", "Z", "V" },
    { "5", "2", "",     "3", "1", "4" },
    { "N", ".", "",     ",", " ", "M" },
    { "6", "9", "-",    "8", "0", "7" },
    { "Y", "O", "RETURN", "I", "P", "U" },
    { "H", "L", ":",    "K", ";", "J" },
};
enum { VK_RETURN = 13, VK_CTRL = 0x81, VK_SHIFT };

static void vz_keys_register(vz200_t *z) {
    kbd_init(&z->kbd, 2);
    for (int row = 0; row < 8; row++)
        for (int col = 0; col < 6; col++) {
            const char *n = vz_keys[row][col];
            if (!n[0]) continue;
            int key;
            if (n[1] == 0) key = (unsigned char)n[0];
            else if (!strcmp(n, "RETURN")) key = VK_RETURN;
            else if (!strcmp(n, "CTRL")) { kbd_register_modifier(&z->kbd, 1, col, row); key = VK_CTRL; }
            else { kbd_register_modifier(&z->kbd, 0, col, row); key = VK_SHIFT; }
            kbd_register_key(&z->kbd, key, col, row, 0);
            if (n[1] == 0) {                /* the shifted legends of the digits */
                static const char *const from = "123456789", *const to = "!\"#$%&'()";
                const char *q = strchr(from, n[0]);
                if (q && n[0]) kbd_register_key(&z->kbd, (unsigned char)to[q - from], col, row, 1);
            }
        }
}

static void vz_create(board_t *b) {
    vz200_t *z = VZ(b);
    sim_t *s = &b->sim;
    z->p_cpu = sim_find_part(s, "U4");
    z->p_vdg = sim_find_part(s, "U15");
    /* The schematic ties the 6847's INV pin straight to data bit 6, as the MC-10 has it, and the ROM writes plain codes (bit 6 clear, e.g. space = $20).
     * David's real Laser 200 shows black letters on green, which the 6847 draws for INV high, so the dots are drawn the other way round here.
     * Why the board does it is not known: U15 pin 32 to U7 pin 16 has to be checked (see docs/VALIDATION_STATUS.md). */
    coco_vdg_flip_text(&b->sim, z->p_vdg, 1);
    z->p_osc = sim_find_part(s, "U13");
    z->p_rom[0] = sim_find_part(s, "U9");
    z->p_rom[1] = sim_find_part(s, "U10");
    z->p_vram = sim_find_part(s, "U7");
    z->p_ram = sim_find_part(s, "U102");
    z->pin_clk = part_pin(&s->parts[z->p_cpu], Z_CLK);
    for (int i = 0; i < s->nparts; i++) s->parts[i].user = b;
    vz_find_roms(b);
    for (int i = 901; i <= 908; i++) { char ref[8]; snprintf(ref, sizeof(ref), "D%d", i); vz_make_diode(b, ref); }
    /* The 6K8 resistors R908-R918 between the CPU's address lines and the video RAM's address bus (the 6847's DA lines) do logic: the 6847 drives the
     * RAM's address while /MS is high, the CPU's address comes through the resistors while it is low. */
    for (int i = 908; i <= 918; i++) {
        char ref[8]; snprintf(ref, sizeof(ref), "R%d", i);
        part_t *p = vz_find(b, ref);
        if (p && p->state && ((resistor_state_t *)p->state)->nel) element_set_type(s, p, 0, EL_SERIES);
    }
    /* KR lines and KD lines at the keyboard connector J903 (the key joins a KR line to a KD line) */
    static const int kr_pad[8] = { 3, 2, 1, 4, 5, 8, 7, 6 }, kd_pad[6] = { 10, 12, 14, 11, 13, 9 };
    for (int i = 0; i < 8; i++) z->pin_kr[i] = vz_pin_of(b, "J903", kr_pad[i]);
    for (int i = 0; i < 6; i++) z->pin_kd[i] = vz_pin_of(b, "J903", kd_pad[i]);
    z->pin_rst = vz_pin_of(b, "R15", 2);                    /* the reset RC node (C25, R15, D900), held low at power on */
    b->pin_reset = -1;                                      /* the VZ200 has no reset button */
    b->pin_reset_gnd = -1;
    vz_keys_register(z);
    memset(z->key_matrix, 0, sizeof(z->key_matrix));
    char name[16];
    int bit = 0;
    static const struct { const char *fmt; int n; } buses[] = { { "A%d", 16 }, { "D%d", 8 } };
    for (size_t k = 0; k < sizeof(buses) / sizeof(buses[0]); k++)
        for (int i = 0; i < buses[k].n; i++) {
            snprintf(name, sizeof(name), buses[k].fmt, i);
            sim_set_bus_bit(s, sim_find_net(s, name), bit++);
        }
}

static void vz_power_on(board_t *b) {
    vz200_t *z = VZ(b);
    z->cpu_pins = z80_init(&z->cpu);
    z->in_reset = true;
    z->clk = 0;
    z->xtal = 0;
    z->reset_until = VZ_RES_STEPS;
    memset(z->key_matrix, 0, sizeof(z->key_matrix));
    vz_keys_register(z);
    memset(b->screen, 0, (size_t)COCO_FB_W * COCO_FB_H * sizeof(uint32_t));
}

static void vz_joins(board_t *b) {
    vz200_t *z = VZ(b);
    sim_t *s = &b->sim;
    for (int row = 0; row < 8; row++)
        for (int col = 0; col < 6; col++) {
            if (!((z->key_matrix[row] >> col) & 1)) continue;
            int pr = z->pin_kr[row], pc = z->pin_kd[col];
            if (pr < 0 || pc < 0 || s->pins[pr].fault == PF_OPEN || s->pins[pc].fault == PF_OPEN) continue;
            sim_join(s, s->pins[pr].net, s->pins[pc].net);
        }
}

static void vz_sync_keys(board_t *b) {
    vz200_t *z = VZ(b);
    bool changed = false;
    for (int row = 0; row < 8; row++) {
        uint8_t m = (uint8_t)z->kbd.scanout_column_masks[row];
        if (m != z->key_matrix[row]) { z->key_matrix[row] = m; changed = true; }
    }
    if (changed) board_rebuild(b);
}
static void vz_key_down(board_t *b, int key) { kbd_key_down(&VZ(b)->kbd, key); vz_sync_keys(b); }
static void vz_key_up(board_t *b, int key) { kbd_key_up(&VZ(b)->kbd, key); vz_sync_keys(b); }
static void vz_frame_update(board_t *b, uint32_t us) { kbd_update(&VZ(b)->kbd, us); vz_sync_keys(b); }

static int vz_host_key(int keycode) {
    switch (keycode) {
    case SAPP_KEYCODE_ENTER: case SAPP_KEYCODE_KP_ENTER: return VK_RETURN;
    case SAPP_KEYCODE_LEFT_SHIFT: case SAPP_KEYCODE_RIGHT_SHIFT: return VK_SHIFT;
    case SAPP_KEYCODE_LEFT_CONTROL: case SAPP_KEYCODE_RIGHT_CONTROL: return VK_CTRL;
    default: return 0;
    }
}
static int vz_host_char(int c) { return (c >= 'a' && c <= 'z') ? c - 32 : c; }     /* capitals only */

/* The picture is the 6847's, as it drew it. */
static void vz_monitor(board_t *b, uint32_t *out) {
    const uint32_t *fb = coco_vdg_screen(&b->sim, VZ(b)->p_vdg);
    memcpy(out, fb, (size_t)COCO_FB_W * COCO_FB_H * sizeof(uint32_t));
}

/* ------------------------------------------------------------------------ */
/* Time                                                                      */
/* ------------------------------------------------------------------------ */

static void vz_step(board_t *b) {
    vz200_t *z = VZ(b);
    sim_t *s = &b->sim;
    z->xtal = (uint8_t)!z->xtal;
    if (z->p_osc >= 0) sim_mark_dirty(s, z->p_osc);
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

static void vz_run(board_t *b, int cycles) {
    vz200_t *z = VZ(b);
    sim_t *s = &b->sim;
    for (int i = 0; i < cycles; i++) {
        s->cycle++;
        if (z->pin_rst >= 0) sim_drive(s, z->pin_rst, (s->cycle * 2) < z->reset_until ? DRV_LO : DRV_Z);
        for (int k = 0; k < VZ_STEPS_PER_CYCLE; k++) vz_step(b);
    }
}

static void vz_destroy(board_t *b) { (void)b; }

static const char *vz_cpu_status(board_t *b) {
    const vz200_t *z = VZ(b);
    if (b->sim.parts[z->p_cpu].dead) return "dead";
    if (!z->rom_ok) return "no ROM (put vtechv12U9.bin and vtechv12u10.bin, 8192 bytes each, in roms/laser200)";
    return z->in_reset ? "in reset" : "running";
}
static void vz_cpu_regs(board_t *b, char *buf, int len) {
    const z80_t *c = &VZ(b)->cpu;
    snprintf(buf, (size_t)len, "PC=%04X SP=%04X AF=%04X BC=%04X DE=%04X HL=%04X IX=%04X IY=%04X",
             c->pc, c->sp, c->af, c->bc, c->de, c->hl, c->ix, c->iy);
}

static const file_kind_t *vz_file_kind(const char *path, char *info, int len, bool *bad) {
    (void)path; (void)info; (void)len; (void)bad;
    return NULL;
}
static bool vz_load_file(board_t *b, const char *path, bool run, char *msg, int msglen) {
    (void)b; (void)path; (void)run;
    snprintf(msg, (size_t)msglen, "the Laser 200 doesn't load programs: it is a board to troubleshoot");
    return false;
}

static void vz_print_text(board_t *b) {
    vz200_t *z = VZ(b);
    if (z->p_vram < 0) return;
    const uint8_t *cells = ((const uint8_t *)b->sim.parts[z->p_vram].state);      /* the 6116 model's cells: the screen at $7000 */
    for (int y = 0; y < 16; y++) {
        char line[33];
        for (int x = 0; x < 32; x++) {
            int raw = cells[y * 32 + x], c = raw & 0x3F;
            line[x] = (raw & 0x80) ? '#' : (char)(c < 0x20 ? c + 0x40 : c);
        }
        line[32] = 0;
        printf("%s\n", line);
    }
}

const machine_t machine_vz200 = {
    .id = "vz200",
    .name = "VTech Laser 200",
    .issue = "UPC 700340",
    .board_name = "Laser 200 / VZ200 PAL (netlist from the redrawn KiCad schematic, not yet checked on the board)",
    .size = sizeof(vz200_t),
    .data = &bd_vz200,
    .sim = { .rail_of = vz_rail_of, .kind_of = vz_kind_of, .cycles_per_us = 3.579545 },
    .cpu_hz = VZ_FREQ,
    .cycles_per_frame = VZ_CYCLES_PER_FRAME,
    .steps_per_cycle = VZ_STEPS_PER_CYCLE,
    .screen_w = COCO_FB_W, .screen_h = COCO_FB_H,
    .ready_cycles = 2 * (uint64_t)VZ_FREQ,
    .parts = vz_part_defs, .nparts = sizeof(vz_part_defs) / sizeof(vz_part_defs[0]),
    .conns = vz_conn_defs, .nconns = sizeof(vz_conn_defs) / sizeof(vz_conn_defs[0]),
    .link_resistors = "",
    .crystals = "Y900 Y902",
    .diodes = "D", .jumpers = "JP", .supplies = "",
    .keys_help = "Keys: type (capitals without Shift); Left Shift = SHIFT, Ctrl = CTRL, Enter = RETURN",
    .reset_help = "The VZ200 has no reset button: switch the power off and on",
    .create = vz_create,
    .destroy = vz_destroy,
    .power_on = vz_power_on,
    .run = vz_run,
    .joins = vz_joins,
    .key_down = vz_key_down,
    .key_up = vz_key_up,
    .frame_update = vz_frame_update,
    .host_key = vz_host_key,
    .host_char = vz_host_char,
    .monitor = vz_monitor,
    .files_title = "Open a file",
    .file_kind = vz_file_kind,
    .load = vz_load_file,
    .cpu_status = vz_cpu_status,
    .cpu_regs = vz_cpu_regs,
    .print_text = vz_print_text,
};
