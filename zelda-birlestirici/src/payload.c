typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32;
#define REG(a) (*(volatile u16 *)(0x04000000 + (a)))
#define ALTTP_ENTRY 0x080000C0u
#define TMC_ENTRY   0x08800000u
extern const u16 gfx_pal[256];
extern const u16 gfx_menu[2][240 * 160 / 2];

/* ---- EEPROM -> SRAM: her oyuna ayrı 8 KB ---- */
#define SRAM ((volatile u8 *)0x0E000000)
#define BAD_ADDR 0x80FF

static inline u16 slot_read(u32 base, u16 block, u8 *out) {
    if (block >= 0x400) return BAD_ADDR;
    u16 wait = REG(0x204);
    REG(0x204) = wait | 3;
    volatile u8 *p = SRAM + base + block * 8;
    for (int i = 0; i < 8; i++) out[i] = p[i];
    REG(0x204) = wait;
    return 0;
}
static inline u16 slot_write(u32 base, u16 block, const u8 *in) {
    if (block >= 0x400) return BAD_ADDR;
    u16 wait = REG(0x204);
    REG(0x204) = wait | 3;
    volatile u8 *p = SRAM + base + block * 8;
    for (int i = 0; i < 8; i++) p[i] = in[i];
    REG(0x204) = wait;
    return 0;
}
u16 alttp_read(u16 b, u8 *d)        { return slot_read(0x0000, b, d); }
u16 alttp_write(u16 b, const u8 *d) { return slot_write(0x0000, b, d); }
u16 tmc_read(u16 b, u8 *d)          { return slot_read(0x2000, b, d); }
u16 tmc_write(u16 b, const u8 *d)   { return slot_write(0x2000, b, d); }

/* ---- Menü ---- */
static void vsync(void) {
    while (REG(6) >= 160) {}
    while (REG(6) < 160) {}
}
static u16 keys(void) { return ~REG(0x130) & 0x3FF; }

u32 menu(void) {
    u32 sel = 0;
    REG(0x204) = 0;
    REG(0) = 0x80;
    REG(0x20) = 0x100; REG(0x22) = 0; REG(0x24) = 0; REG(0x26) = 0x100;
    *(volatile u32 *)0x04000028 = 0; *(volatile u32 *)0x0400002C = 0;
    REG(0x0C) = 0; REG(0x4C) = 0;
    for (int i = 0; i < 256; i++) ((volatile u16 *)0x05000000)[i] = gfx_pal[i];
    for (int p = 0; p < 2; p++)
        for (int i = 0; i < 240 * 160 / 2; i++)
            ((volatile u16 *)(0x06000000 + p * 0xA000))[i] = gfx_menu[p][i];
    REG(0x50) = 0xC4; REG(0x54) = 16;       /* karartma */
    vsync();
    REG(0) = 0x404;
    for (int y = 16; y >= 0; y--) { REG(0x54) = y; vsync(); }
    while (keys()) vsync();                 /* soft reset tuşları bırakılsın */
    u16 prev = 0;
    for (;;) {
        vsync();
        u16 k = keys(), hit = k & ~prev;
        prev = k;
        if (hit & 0x40) sel = 0;
        if (hit & 0x80) sel = 1;
        if (hit & 0x04) sel ^= 1;
        REG(0) = 0x404 | (sel << 4);
        if (hit & 0x09) break;
    }
    for (int y = 0; y <= 16; y++) { REG(0x54) = y; vsync(); }
    while (keys()) vsync();
    return sel ? TMC_ENTRY : ALTTP_ENTRY;
}
