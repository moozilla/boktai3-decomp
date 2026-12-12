#include "scene/actor/scene_actor_effects.h"

s32 EffectGroup_FadeFirstActive(void *);

void SceneActorEffects_AdvanceSteps(struct ChaseActor *actor, s32 count)
{
    if (actor->group.effectConfig.active == 1 && count > 0) {
        s32 i = count;
        do {
            EffectGroup_FadeFirstActive(&actor->group.effectConfig);
        } while (--i != 0);
    }
}
