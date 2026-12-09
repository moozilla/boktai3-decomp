#include "global.h"
struct T {
    u16 a, b, c, d;
};
struct V {
    u16 a, b, c;
};
static const struct T sNidhoggrLowerSweepBurstOffsets[] = {
    {0xC00, 0, 0xFD80}, {0xC00, 0, 0xFCC0}, {0xC00, 0, 0xFC00}, {0xC00, 0, 0xFB40},
    {0xC00, 0, 0xFA80}, {0xC00, 0, 0xF9C0}, {0xC00, 0, 0xF900}};
void SpriteParticle_SpawnBatch(struct V *, s32, s32, s32, s32);
void Sound_PlaySongChecked(s32);
void Nidhoggr_CreateLowerSweepBurst(struct V *p)
{
    struct V v;
    s32 i;

    for (i = 0; i < 7; i++) {
        struct V *q = &v;
        const struct T *t = &sNidhoggrLowerSweepBurstOffsets[i];

        q->a = p->a + t->a;
        q->b = p->b + t->b;
        q->c = p->c + t->c;
        SpriteParticle_SpawnBatch(&v, 1, 2, 1, 0x154);
    }
}
