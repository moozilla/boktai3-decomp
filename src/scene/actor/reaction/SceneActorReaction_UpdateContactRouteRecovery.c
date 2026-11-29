#include "global.h"
#include "scene/motion/scene_actor_chase.h"
#include "engine/engine.h"
#include "scene/collision/scene_actor_delayed_response.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "engine/word_flags.h"
#include "scene/actor/scene_actor_drawable_flags.h"

static inline void Reaction_SetDrawMode(struct ChaseActor *actor, u32 mode)
{
    if (!actor->base.drawableKind)
        ((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sprite.priority =
            mode;
    else
        ((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile.attribute1A = mode;
}
void SceneActorReaction_UpdateContactRouteRecovery(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    struct ContactCollider *collider = &actor->base.colliderA;
    u8 prepared = SceneActorReaction_TakePrepared(actor);
    u32 *motion = &actor->base.statusFlags;

    if (prepared) {
        SceneActorReaction_ResetRouteControl(actor, &group->common.control);
        SceneActorAnimation_SelectDirectionFlagsVariant((void *)actor, 3, 1);
        collider->flags |= 4;
        collider->responseValue = 0;
        ActorStatus_ClearDrawableFlags(actor, 1);
        actor->base.attachmentTimer = 0;
        Reaction_SetDrawMode(actor, 2);
        ActorShadow_Enable(actor->base.shadow);
        SceneActorChase_ClearWordFlags(&actor->base.statusFlags, 0x80000);
        HalfwordFlags_Clear(&actor->base.placementFlags, 0x20);
        SceneActorChase_ClearBehaviorFlags(actor, 0x400000);
        motion = &actor->base.statusFlags;
    }
    if (Flags_MaskedWord(0x10, motion)) {
        if (actor->base.health <= 1) {
            s32 zero = 0;
            actor->base.health = zero;
            SceneActorChase_SetMotionFlags(actor, 8);
            SceneActorTerrain_InstallControl(actor, actor->base.onDefeat, 0x11);
            SceneActorTerrain_EnterState(actor, 3, 0, 0);
        } else {
            SceneActorChase_SetBehaviorFlags(actor, 0x400000);
            SceneActorChase_ClearWordFlags(motion, 4);
            collider->flags &= ~4;
            Chase_SnapToRoute(group->destination, (u8 *)&group->homeRoute);
            if (!Chase_TryRoute(actor, group->route, &actor->base.body.position,
                                group->destination)) {
                SceneActorTerrain_InstallControl(actor, SceneActorControl_OnIdle, 0);
                SceneActorTerrain_EnterState(actor, 3, 0, 0);
            } else {
                group->destination->pad = 1;
                SceneActorTerrain_EnterState(actor, 3, 1, 0);
                SceneActorTerrain_InstallControl(actor, SceneActorReaction_RestoreAfterDelay, 14);
                SceneActorChase_SetBehaviorFlags(actor, 0x10);
                actor->base.field2C2 = 0x40;
                SceneActorDelay_Prepare((void *)&group->saved, actor->base.onAlternateEntry, 7, 30);
            }
        }
    }
}
