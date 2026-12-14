#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/actor/scene_actor_reset.h"

// confidence=low: resets reaction state when damage flag 0x4000 is set.

void SceneActorMovement_ProjectProbe(void *, u32, u32);
void SceneActorTerrain_ClearCollisionTimers(void *);
void ActorAttachment_ReleasePartsResource(void *, u32, u32);

u32 SceneActorReaction_ResetFlaggedState(struct ChaseActor *actor)
{
    if (actor->base.hitReactionFlags & 0x4000) {
        u32 bit;
        s32 initial = actor->base.attachmentRestart;
        actor->base.attachmentTimer = initial;
        SceneActorMovement_ProjectProbe(actor, 0, 0);
        SceneActorTerrain_ClearCollisionTimers(actor);
        {
            u16 *flags = &actor->base.reactionFlags;
            u32 mask = ~0x9CB;
            *flags &= mask;
        }
        bit = 2;
        {
            u16 mask = bit;
            actor->base.motionFlags |= mask;
        }
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
        actor->base.colliderA.responseValue = 38;
        if (actor->base.motionFlags & bit)
            ActorAttachment_ReleasePartsResource(actor->group.attachment, 3, actor->base.body.id);
        return 1;
    }
}
