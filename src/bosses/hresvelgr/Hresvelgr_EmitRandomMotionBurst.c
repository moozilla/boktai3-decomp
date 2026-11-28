#include "bosses/hresvelgr/hresvelgr_travel.h"
#include "effects/bat_flock.h"
#include "engine/math/monster_particle_random.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"

void Hresvelgr_SetAnimation(struct HresvelgrTravelActor *, void *, void *, u32, u32, u32);
void *HresvelgrMotion_CreateWithDelta(void *, struct ContactPosition *, u32, u32);
void Sound_PlaySong(u32);
s32 Callback_InvokeActor(void *, void *);
static inline void emitBurst(struct ContactPosition *emitter)
{
    int i;

    for (i = 0; i < 4; ++i) {
        struct ContactPosition delta = {0};
        union RandomTableView table = {gRandomTable};
        delta.x = (ParticleRandom_ReadDirectSample(table.samples) & 15) - 8;
        delta.y = ParticleRandom_ReadDirectSample(table.samples) & 7;
        delta.z = (ParticleRandom_ReadDirectSample(table.samples) & 15) - 8;
        HresvelgrMotion_CreateWithDelta(emitter, &delta, randomValue() % 4, 60);
    }
}
void Hresvelgr_EmitRandomMotionBurst(struct HresvelgrTravelActor *actor)
{
    if (actor->changed) {
        actor->changed = 0;
        Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData, 15, 1, 4);
        actor->reactionStage = 8;
        emitBurst(&actor->animation.position);
        Sound_PlaySong(0x4d1);
    }
    if (!(u8)Callback_InvokeActor(actor, actor->callback) && actor->animationCompletions > 9) {
        Hresvelgr_SetFlags(actor, 0x10000000);
        actor->finished = 1;
    }
}
