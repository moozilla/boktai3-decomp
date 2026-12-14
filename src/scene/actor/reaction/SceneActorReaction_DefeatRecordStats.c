#include "global.h"
#include "engine/runtime.h"
#include "scene/actor/scene_actor_defeat_rewards.h"
#include "scene/actor/scene_actor_reaction.h"
#include "scene/actor/scene_actor_reset.h"
#include "scene/actor/scene_actor_status.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/motion/scene_actor_terrain_reaction.h"

u32 SceneActorReaction_DefeatRecordStats(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;

    ActorStatus_ReleaseContact(actor);
    if (actor->base.health <= 0) {
        SceneActorChase_ClearFlagComponent(
            (struct SceneActorChaseFlags16 *)&actor->base.reactionFlags, 0x49CB);
        actor->base.hitLockTimer = 0;
        if (SceneActorChase_HasPlacementFlags(actor, 0x200))
            MotionTarget_SetFlag(&group->common.motionTarget, MOTION_TARGET_UNAVAILABLE);
        SceneActorChase_SetControl(actor, actor->base.onDefeat, 17);
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
        SceneActor_AwardDefeat(actor);
        return 1;
    }
    return (u8)Callback_InvokeActor(actor, actor->base.onContact);
}
