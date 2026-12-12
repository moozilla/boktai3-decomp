/* Exercise each accessory in PlayerAction_RefreshFlagState on a fresh
 * player. The fixtures modify only the accessory descriptors. No save. */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef void (*Refresh)(void *, void *, int);

void Run(void)
{
    Refresh refresh = (Refresh)0x0813EDDD;
    u8 *game = (u8 *)0x02004000;
    u8 *player = (u8 *)0x02008000;
    u32 *out = (u32 *)0x02002000;
    const u8 *outfits = (const u8 *)0x08E8A000;
    unsigned item, i;

    *(u8 *volatile *)0x02000710 = game;
    for (i = 0; i < 4; i++)
        *(short *)(game + 0x58 + 2 * i) = -1;
    for (item = 0; item < 96; item++) {
        for (i = 0; i < 0x1000; i++)
            player[i] = 0;
        for (i = 0; i < 6; i++)
            player[0x450 + i] = 4;
        if (item < 48) {
            refresh(player, player + 0x32C, item);
        } else {
            /* Use nontrivial inventory indices, distinct from the item IDs. */
            for (i = 0; i < 4; i++) {
                u8 id = *outfits++;
                unsigned slot = 11 - i;
                *(short *)(game + 0x58 + 2 * i) = id == 255 ? -1 : (short)slot;
                *(short *)(game + 0x160 + 2 * slot) = id;
            }
            refresh(player, player + 0x32C, -1);
        }
        /* Flag words, six defenses, three bonus halfwords, collision flags,
         * and the resulting palette. Keep each record word aligned. */
        for (i = 0; i < 3; i++)
            *out++ = *(u32 *)(player + 0x444 + 4 * i);
        for (i = 0; i < 6; i++)
            ((u8 *)out)[i] = player[0x450 + i];
        for (i = 0; i < 3; i++)
            ((u16 *)out)[3 + i] = *(u16 *)(player + 0x332 + i * 2);
        out += 3;
        *out++ = *(u32 *)(player + 0x338);
        *out++ = *(u16 *)(player + 0xAB0);
    }
    *out = 0x12345678;
    for (;;) {
    }
}
