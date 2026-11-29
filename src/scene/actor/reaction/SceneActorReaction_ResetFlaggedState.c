#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/actor/scene_actor_reset.h"
#include "engine/word_flags.h"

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
        HalfwordFlags_And(&actor->base.reactionFlags, ~0x9CB);
        bit = 2;
        {
            u16 mask = bit;
            actor->base.motionFlags |= mask;
        }
        SceneActorTerrain_EnterState(actor, 3, 0, 0);
        actor->base.colliderA.responseValue = 38;
        if (actor->base.motionFlags & bit)
            ActorAttachment_ReleasePartsResource(actor->group.attachment, 3, actor->base.body.id);
        return 1;
    }
}
