// MATCHING_CONCESSION: register-pinning
#include "global.h"
#include "engine.h"
extern const s16 gUnk_086149C4[];
struct LinkedEffectVelocity {
    s16 x;
    s16 y;
    s16 z;
    s16 pad;
};
void SceneMovingParticle_Create(void *, void *, s32, s32);
static inline s32 Truncate12(s32 x)
{
    if (x >= 0)
        return x >> 12;
    return -((-x) >> 12);
}

static inline u32 NextRandom(const u16 *table)
{
    u32 index = (gRandomIndex + 1) & 1023;
    gRandomIndex = index;
    return *((const u16 *)((index << 1) + (u32)table));
}

void LinkedEffect_SetVariant(void *position, u8 variant)
{
    register const u16 *table asm("r8") = gRandomTable;
    s32 count;
    struct LinkedEffectVelocity velocity;
    struct LinkedEffectVelocity *v = &velocity;
    s32 angle = variant + 214;
    for (count = 0; count < 6; count++) {
        u32 heading = (u8)angle;
        u32 speed;
        u32 lifetime;
        register const s16 *sine asm("r2");
        speed = (NextRandom(table) & 3) + 4;
        sine = gUnk_086149C4;
        v->x = Truncate12(sine[(heading + 64) & 255] * speed);
        v->y = 0;
        v->z = Truncate12(sine[heading] * speed);
        v->y = NextRandom(table) & 15;
        lifetime = (NextRandom(table) & 15) + 30;
        SceneMovingParticle_Create(position, &velocity, lifetime, 5);
        angle += 14;
    }
}
