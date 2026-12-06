#include "monsters/garmr_statue.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"
// Emits defeat particle bursts for 12 ticks then calls GarmrStatue_HandleDefeat; relative of Statue_UpdateDeath
struct V {
    u16 x;
    u16 y;
    u32 z;
};
struct R {
    u8 a;
    u8 b;
} __attribute__((packed));
void TrapSpellParticles_CreateDefaultBurst(void *, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32,
                                           s32);
void GarmrStatue_HandleDefeat(void *);
s32 GarmrStatue_UpdateDeath(struct GarmrStatue *p)
{
    s16 h = p->defeatDelay;
    if (!h) {
        if ((s32)p->age <= 11) {
            struct V v;
            struct V *q = &v;
            u32 r;
            *q = *(struct V *)&p->sprite.display.position;
            q->y += 128;
            gRandomIndex = (gRandomIndex + 1) & 0x3ff;
            r = (*(&((struct R *)gRandomTable)[gRandomIndex])).a;
            TrapSpellParticles_CreateDefaultBurst(&v, 128, 32, 12, 12, 24, r, 32, 32, 1, h, 512);
        }
        if (p->age == 12) {
            GarmrStatue_HandleDefeat(p);
        }
    }
    return 0;
}
