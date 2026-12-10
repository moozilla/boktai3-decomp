#include "global.h"
#include "scene/actor/scene_actor_reset.h"

void SceneActor_ClearReactionFlags(struct ChaseActor *actor)
{
    if (actor->base.hitReactionFlags & 0xC4000) {
        actor->base.reactionFlags = SceneActorReaction_FlagsAfterEnd(&actor->base.reactionFlags,
                                                                     SCENE_ACTOR_REACTION_HIT_END);
        actor->base.hitLockTimer = 0;
    }
}
