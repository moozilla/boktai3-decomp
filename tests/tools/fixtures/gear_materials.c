/* Test the Solar Smith menu itself, which filters some materials before
 * it calls the result routine. Mirrors the fixture in test_gear.py. */
typedef unsigned char u8;
typedef unsigned int u32;
typedef void (*Filter)(void *);

void Run(void)
{
    Filter swords = (Filter)0x0801AB1D;
    Filter accessories = (Filter)0x0801ABA1;
    u8 *game = (u8 *)0x02001000;
    u8 *menu = (u8 *)0x02004000;
    u32 *out = (u32 *)0x02002000;
    unsigned start, i, equipped;

    *(u8 *volatile *)0x02000710 = game;
    for (start = 0; start <= 33; start += 11) {
        for (i = 0; i < 16; i++) {
            game[0x1C0 + 16 * i] = start + i;
            *(short *)(game + 0x160 + i * 2) = start + i < 48 ? start + i : -1;
        }
        for (equipped = 0; equipped < 2; equipped++) {
            for (i = 0; i < 8; i++)
                *(short *)(game + 0x68 + i * 2) = equipped ? 2 * i : -1;
            for (i = 0; i < 4; i++)
                *(short *)(game + 0x58 + i * 2) = equipped ? 3 * i : -1;
            swords(menu);
            *out++ = *(volatile u32 *)(menu + 0x34);
            accessories(menu);
            *out++ = *(volatile u32 *)(menu + 0x34);
        }
    }
    *(volatile u32 *)out = 0x12345678;
    for (;;) {
    }
}
