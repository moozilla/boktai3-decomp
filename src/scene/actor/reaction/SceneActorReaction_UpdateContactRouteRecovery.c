#include "global.h"
#include "scene/motion/scene_actor_chase.h"
#include "engine/engine.h"
#include "scene/collision/scene_actor_delayed_response.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "engine/word_flags.h"
#include "scene/actor/scene_actor_drawable_flags.h"
#include "scene/actor/scene_actor_health.h"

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
    u32 *status = &actor->base.statusFlags;

    if (prepared) {
        SceneActorReaction_ResetRouteControl(actor, &group->common.control);
        SceneActorAnimation_SelectDirectionFlagsVariant((void *)actor, 3, 1);
        collider->flags |= CONTACT_COLLIDER_DISABLED;
        collider->responseValue = 0;
        ActorStatus_ClearDrawableFlags(actor, 1);
        actor->base.attachmentTimer = 0;
        Reaction_SetDrawMode(actor, 2);
        ActorShadow_Enable(actor->base.shadow);
        SceneActorChase_ClearWordFlags(&actor->base.statusFlags, 0x80000);
        HalfwordFlags_Clear(&actor->base.placementFlags, 0x20);
        SceneActorChase_ClearBehaviorFlags(actor, 0x400000);
        status = &actor->base.statusFlags;
    }
    if (!Flags_MaskedWord(0x10, status))
        return;

    if (actor->base.health <= 1) {
        SceneActorHealth_Set(actor, 0);
        SceneActorChase_SetMotionFlags(actor, 8);
        SceneActorChase_SetControl(actor, actor->base.onDefeat, 0x11);
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
        return;
    }

    SceneActorChase_SetBehaviorFlags(actor, 0x400000);
    SceneActorChase_ClearWordFlags(status, 4);
    collider->flags &= ~CONTACT_COLLIDER_DISABLED;
    Chase_SnapToRoute(group->destination, (u8 *)&group->homeRoute);
    if (!Chase_TryRoute(actor, group->route, &actor->base.body.position, group->destination)) {
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0);
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
    } else {
        group->destination->pad = 1;
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 1, 0);
        SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAfterDelay, 14);
        SceneActorChase_SetBehaviorFlags(actor, 0x10);
        actor->base.animationDurationScale = 0x40;
        SceneActorDelay_Prepare(&group->response, actor->base.onAlternateEntry, 7, 30);
    }
}
