#include "bosses/hresvelgr/hresvelgr_travel.h"
#include "engine/math/monster_particle_random.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"

void Hresvelgr_SetAnimation(struct HresvelgrTravelActor *, void *, void *, u32, u32, u32);
void *HresvelgrMotion_CreateWithDelta(void *, struct ContactPosition *, u32, u32);
void Sound_PlaySong(u32);
s32 Callback_InvokeActor(void *, void *);
void Hresvelgr_SetCosineScaledVelocity(void *, s32, s32);
static inline s32 Hresvelgr_DrawMotionSample(const u16 **sample)
{
    gRandomIndex = (gRandomIndex + 1) & 1023;
    *sample += gRandomIndex;
    return **sample;
}

static inline void Hresvelgr_EmitMotionBurst(struct ContactPosition *emitter)
{
    int i;

    for (i = 0; i < 4; ++i) {
        struct ContactPosition delta = {0};
        const u16 *samples = gRandomTable;
        delta.x = (ParticleRandom_ReadDirectSample(samples) & 15) - 8;
        delta.y = ParticleRandom_ReadDirectSample(samples) & 7;
        delta.z = (ParticleRandom_ReadDirectSample(samples) & 15) - 8;
        HresvelgrMotion_CreateWithDelta(emitter, &delta, Hresvelgr_DrawMotionSample(&samples) % 4,
                                        60);
    }
}
// confidence=low: oscillates side-relative velocity during a four-entry burst animation.
void Hresvelgr_UpdateOscillatingMotionBurst(struct HresvelgrTravelActor *actor, s32 tick)
{
    struct HresvelgrTravelActor *saved = actor;
    if (actor->changed) {
        actor->changed = 0;
        Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData, 15, 1, 4);
        actor->reactionStage = 8;
        Hresvelgr_EmitMotionBurst(&actor->animation.position);
        Sound_PlaySong(0x4d1);
    }
    Hresvelgr_SetFlags(actor, 12);
    Hresvelgr_SetCosineScaledVelocity(saved, 24, tick << 2);
    if (actor->animationCompletions > 3)
        actor->finished = 1;
}
