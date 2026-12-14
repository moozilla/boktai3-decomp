#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/actor/scene_actor_reaction.h"
#include "scene/motion/scene_actor_chase.h"
#include "scene/actor/scene_actor_drawable_flags.h"
#include "npc/manager/scene_actor_animation.h"

void SceneActorReaction_BeginFadedState(struct ChaseActor *actor)
{
    u32 state;
    struct SceneActorReactionGroup *group = (void *)&actor->group.common;
    if (SceneActorReaction_TakePrepared(actor)) {
        SceneActorReaction_ResetRouteControl(actor, &group->control);
        SceneActorAnimation_SelectDirectionFlagsVariant((void *)actor, 3, 1);
        switch (actor->base.category) {
            case 4:
                Sound_PlaySong(212);
                break;
            case 1:
                Sound_PlaySong(253);
                break;
            case 3:
                SceneActorPlacement_PlayVariantEventSound((void *)actor, 1);
                break;
        }
        {
            struct ContactCollider *collider = &actor->base.colliderA;
            collider->flags |= CONTACT_COLLIDER_DISABLED;
            collider->responseValue = 0;
        }
        ActorStatus_ClearDrawableFlags(actor, 1);
        state = 3;
        actor->base.state = state;
        actor->base.phase = 0;
        actor->base.behavior = 0;
        actor->base.stateTimer = 0;
        actor->base.stateEntered = 1;
        actor->base.attachmentTimer = 0;
        if (actor->base.drawableKind == 0)
            ((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sprite.priority =
                state;
        else
            ((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile.attribute1A =
                state;
        {
            u32 mask = 0x80000;
            actor->base.statusFlags |= mask;
        }
        ActorShadow_Disable(actor->base.shadow);
    }
}
