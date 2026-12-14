#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/actor/scene_actor_reaction.h"

void SceneActorReaction_ResumeAfterAnimation(struct ChaseActor *actor, s32 unusedFrame)
{
    struct SceneActorChaseGroup *group = &actor->group;
    if (SceneActorReaction_TakePrepared(actor)) {
        SceneActorAnimation_SelectDirectionalEntry((void *)actor, 7);
        SceneActorTerrain_ClearCollisionTimers((void *)actor);
        {
            u16 *flags = &actor->base.motionFlags;
            s32 mask = ~2;
            *flags &= mask;
        }
    }
    if (actor->base.restart) {
        actor->base.attachmentTimer = 0;
        actor->base.stepDone = 1;
        {
            u32 mask = 16;
            actor->base.behaviorFlags |= mask;
        }
        SceneActorAnimation_SelectDirectionalEntry((void *)actor, 0);
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 1, 0);
        SceneActorChase_SetControl(actor, group->routeResumeControl, 15);
    }
}
