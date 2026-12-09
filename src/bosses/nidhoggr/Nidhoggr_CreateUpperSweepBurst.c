#include "global.h"
struct T {
    u16 a, b, c, d;
};
struct V {
    u16 a, b, c;
};
static const struct T sNidhoggrUpperSweepBurstOffsets[] = {
    {0xC00, 0, 0x380}, {0xC00, 0, 0x2C0},  {0xC00, 0, 0x200}, {0xC00, 0, 0x140},
    {0xC00, 0, 0x80},  {0xC00, 0, 0xFFC0}, {0xC00, 0, 0xFF00}};
void SpriteParticle_SpawnBatch(struct V *, s32, s32, s32, s32);
void Sound_PlaySongChecked(s32);
void Nidhoggr_CreateUpperSweepBurst(struct V *p)
{
    struct V v;
    s32 i;

    for (i = 0; i < 7; i++) {
        struct V *q = &v;
        const struct T *t = &sNidhoggrUpperSweepBurstOffsets[i];

        q->a = p->a + t->a;
        q->b = p->b + t->b;
        q->c = p->c + t->c;
        SpriteParticle_SpawnBatch(&v, 1, 2, 1, 0x154);
    }
}
