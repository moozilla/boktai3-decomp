#include "engine/engine_pause.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/actor/scene_actor_behavior.h"
#include "global.h"
extern u32 gPlayerSlotStatus[4];

void SceneActorBehavior_DispatchAlternateOrEnterState2(struct ChaseActor *actor)
{
    if (Engine_PauseBits(0x400) ||
        SceneActorBehavior_OverrideBits(4, gPlayerSlotStatus)) {
        SceneActorTerrain_EnterState(actor, 2, 0, 1);
    } else {
        Callback_InvokeActor(actor,
                             actor->base.alternateBehaviorCallbacks[actor->base.behavior2AA]);
    }
}
