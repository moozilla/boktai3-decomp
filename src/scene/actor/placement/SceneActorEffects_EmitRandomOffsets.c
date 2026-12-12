#include "engine/math/random.h"
#include "scene/actor/scene_actor_effects.h"
void SceneActorEffects_EmitRandomOffsets(struct ChaseActor *actor, s32 count, u32 mode, s32 spanX,
                                         s32 spanY, u32 value)
{
    struct SceneActorEffectsOffset offset;
    s32 i;
    offset.z = 0;
    offset.padding = 0;
    for (i = 0; i < count; i++) {
        s32 random = Random_NextSample();
        offset.x = Mod(random >> 4, spanX) - (spanX >> 1);
        random = Random_NextSample();
        offset.y = -Mod(random >> 3, spanY) - 6;
        EffectGroup_Spawn(&actor->group.effectConfig, mode, value, &offset);
    }
}
