/* Run 0801B700 on a temporary GameState in mGBA. Sweep all pairs, both
 * timing windows and all 1024 possible cursors. Menu offsets are relative
 * to the beginning of struct ResultMenu in result_tutorial.h. */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef void (*Apply)(void *);

void Run(void)
{
    Apply apply = (Apply)0x0801B701;
    u8 *game = (u8 *)0x02001000;
    u8 *menu = (u8 *)0x02001C00;
    u32 *entry = (u32 *)(game + 0x1C0);
    u32 *out = (u32 *)0x02002000;
    unsigned kind, item, wide;
    unsigned i = 0;

    *(u8 *volatile *)0x02000710 = game;
    for (kind = 0; kind < 49; kind++) {
        for (item = 0; item < 48; item++) {
            for (wide = 0; wide < 2; wide++) {
                *(u16 *)(game + 0x160) = item;
                entry[0] = kind | ((i & 4) ? 0 : (1000 << 16));
                entry[1] = 1;
                entry[2] = 2;
                entry[3] = 1 | (*(u8 *)(0x08E6092C + 32 * kind + 22) << 8);
                *(u16 *)(menu + 0xA0) = i & 31;
                *(u16 *)(menu + 0xA2) = 7;
                *(u16 *)(menu + 0xA4) = (i >> 5) & 15;
                *(u16 *)(menu + 0xA6) = 3;
                menu[0xBC] = wide;
                *(volatile u32 *)0x03005304 = i & 1023;
                apply(menu);
                *out++ = entry[0];
                *out++ = entry[1];
                *out++ = entry[2];
                *out++ = entry[3];
                *out++ = menu[0xC5] | (menu[0xC6] << 8) | (*(u16 *)(menu + 0xC8) << 16);
                *out++ = *(volatile u32 *)0x03005304;
                ++i;
            }
        }
    }
    *(volatile u32 *)out = 0x12345678;
    for (;;) {
    }
}
