#include "global.h"
#include "engine/runtime.h"
#include "scene/actor/scene_actor_defeat_rewards.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/actor/scene_actor_reaction.h"

u32 SceneActorReaction_RecordDefeat(struct ChaseActor *actor)
{
    if (actor->base.health <= 0) {
        SceneActorChase_ClearFlagComponent(
            (struct SceneActorChaseFlags16 *)&actor->base.reactionFlags, 0x49CB);
        SceneActorChase_SetControl(actor, actor->base.onDefeat, 17);
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
        SceneActor_AwardDefeat(actor);
        return 1;
    }
    return (u8)Callback_InvokeActor(actor, actor->base.onContact);
}
