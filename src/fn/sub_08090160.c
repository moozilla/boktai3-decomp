// MATCHING_CONCESSION: register-pinning
#include "global.h"

// confidence=low: emits three debris particles during the Slime death reaction.

struct Position {
    s16 x, y, z, pad;
};
struct Actor {
    u8 pad[0x1E0];
    u16 a;
    u8 pad2[4];
    u16 b;
};
extern u32 gUnk_03005308;
extern const u16 gUnk_0203B400[];
extern const s16 gUnk_086149C4[];
void SpriteProjectile_Create(void *, void *, u32, u32, s32, s32, s32, s32, s32, s32, s32, s32, s32,
                             s32, s32);
static inline s32 Scale(s32 x)
{
    if (x >= 0)
        return x >> 12;
    return -((-x) >> 12);
}
static inline u16 Rand(void)
{
    const u16 *table = gUnk_0203B400;
    u32 index = (gUnk_03005308 + 1) & 1023;
    gUnk_03005308 = index;
    index *= 2;
    return *(const u16 *)((u32)table + index);
}
static inline void Polar(s32 angle, struct Position *v, s32 radius, u32 mask)
{
    v->x = Scale(gUnk_086149C4[(angle + 64) & mask] * radius);
    v->y = 0;
    v->z = Scale(gUnk_086149C4[angle & 255] * radius);
}
// confidence=low: death burst of three debris particles.
#define BURST(v)                                                                                   \
    {                                                                                              \
        u32 mask = 255;                                                                            \
        s32 angle;                                                                                 \
        angle = Rand() & 255;                                                                      \
        Polar(angle, &v, (Rand() & 15) + 6, mask);                                                 \
    }
void Slime_EmitDeathDebris(struct Actor *input)
{
    register struct Actor *p asm("r6") = input;
    struct Position v;
    u16 *a;
    u16 *b;
    u8 *pos;
    BURST(v)
    v.y = 0x30;
    a = &p->a;
    b = &p->b;
    asm("" : : "r"(a));

    {
        u32 sum = *a + *b;
        pos = (u8 *)p + 0x5C;
        SpriteProjectile_Create(pos, &v, 0xB96C, 0xA929, 6, 0x18, 0x200, 0, sum, 0, 0, 0, 0, 0, 0);
    }
    BURST(v)
    v.y = 0x25;
    {
        u32 sum = *a + *b;
        SpriteProjectile_Create(pos, &v, 0xB96C, 0xA929, 7, 0x18, 0x200, 0, sum, 0, 0, 0, 0, 0, 0);
    }
    BURST(v)
    v.y = 0x20;
    {
        u32 sum = *a + *b;
        SpriteProjectile_Create(pos, &v, 0xB96C, 0xA929, 7, 0x18, 0x200, 0, sum, 1, 0, 0, 0, 0, 0);
    }
}
