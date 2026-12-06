#include "global.h"
/* Tentative family name; owner and variant are retained by the task. */
struct ParticleEffect {
    u8 pad[0x18];
    u8 variant;
    u8 pending;
    u8 stopFlags;
    u8 stopped;
    void *owner;
};
void OrbitEffect_Initialize(struct ParticleEffect *, u32);
void ActionFlashBurst_InitGlowSprite(struct ParticleEffect *, u32);
void RadialBurstEffect_InitEmitter(struct ParticleEffect *);
void Sound_PlaySong(u32);
s32 ActionFlash_Initialize(struct ParticleEffect *p, void *owner, u32 a, u32 b, u32 variant,
                              u32 flags)
{
    p->variant = variant;
    p->owner = owner;
    OrbitEffect_Initialize(p, b);
    ActionFlashBurst_InitGlowSprite(p, a);
    RadialBurstEffect_InitEmitter(p);
    if (variant == 0)
        Sound_PlaySong(0x39C);
    else
        Sound_PlaySong(0x39D);
    p->stopFlags = flags;
    return 0;
}
