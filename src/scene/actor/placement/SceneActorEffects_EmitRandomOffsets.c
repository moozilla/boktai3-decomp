#include "scene/actor/scene_actor_effects.h"
#include "engine/math/monster_particle_random.h"
void SceneActorEffects_EmitRandomOffsets(struct ChaseActor *actor, s32 count, u32 mode, s32 spanX,
                                         s32 spanY, u32 value)
{
    struct SceneActorEffectsOffset offset;
    s32 i;
    offset.z = 0;
    offset.padding = 0;
    for (i = 0; i < count; i++) {
        const u16 *samples = gRandomTable;
        s32 random;
        gRandomIndex = (gRandomIndex + 1) & 1023;
        random = *ParticleRandom_SampleAddress(samples, gRandomIndex);
        offset.x = Mod(random >> 4, spanX) - (spanX >> 1);
        gRandomIndex = (gRandomIndex + 1) & 1023;
        samples = ParticleRandom_SampleAddress(samples, gRandomIndex);
        random = *samples;
        offset.y = -Mod(random >> 3, spanY) - 6;
        EffectGroup_Spawn(actor->group.effectConfig, mode, value, &offset);
    }
}
