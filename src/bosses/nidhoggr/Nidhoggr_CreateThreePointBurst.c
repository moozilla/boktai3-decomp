#include "global.h"
struct T {
    u16 a, b, c, d;
};
struct V {
    u16 a, b, c;
};
static const struct T sNidhoggrThreePointBurstOffsets[] = {{0}, {0, 0, 0xFF80}, {0xFFA0, 0, 0x60}};
void SpriteParticle_SpawnBatch(struct V *, s32, s32, s32, s32);
void Sound_PlaySongChecked(s32);
void Nidhoggr_CreateThreePointBurst(struct V *p)
{
    struct V v;
    s32 i;

    for (i = 0; i < 3; i++) {
        struct V *q = &v;
        const struct T *t = &sNidhoggrThreePointBurstOffsets[i];

        q->a = p->a + t->a;
        q->b = p->b + t->b;
        q->c = p->c + t->c;
        SpriteParticle_SpawnBatch(&v, 1, 2, 1, 0x154);
    }
    Sound_PlaySongChecked(0x1bd);
}
