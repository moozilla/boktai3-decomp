#ifndef GUARD_SCENE_ACTOR_KNOCKBACK_H
#define GUARD_SCENE_ACTOR_KNOCKBACK_H

#include "engine/math/math_shift.h"
#include "engine/word_flags.h"
#include "scene/actor/scene_actor_reaction.h"
#include "scene/actor/scene_actor_status.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/motion/scene_actor_turn.h"

static inline void SceneActorKnockback_ResetTurn(struct ChaseActor *actor)
{
    struct SceneActorRegistryControl *control;

    actor->base.animationDurationScale = 64;
    actor->group.common.gate.flags = 0;
    actor->group.common.gate.counter = 0;
    ActorStatus_ClearMotionFlags(actor, 0x380);
    ActorStatus_ClearTrackingFlags(&actor->base.tracking, 0x18);

    control = &actor->group.common.control;
    if (SceneActorTurn_ActorFlags(actor, 0x200000)) {
        SceneActorChase_ClearWordFlags(&actor->base.statusFlags, ROOM_ACTOR_STATUS_INTERACTING);
        SceneActorChase_ClearMotionFlags(actor, 0x200);
        control->mode = 0;
        control->targetId = 0;
        control->timer = 0;
    }
    SceneActorChase_ClearMotionFlags(actor, 0x400);
    actor->group.turn.turnsRemaining = -1;
}

static inline void SceneActorKnockback_ResetMotion(struct ChaseActor *actor,
                                                   struct SceneActorChaseGroup *group)
{
    SceneActorChase_SetMotionFlags(actor, 2);
    SceneActorChase_ClearMotionFlags(actor, 0x17A9);
    SceneActorKnockback_ResetTurn(actor);

    /* The route reset repeats the turn reset's animationDurationScale and tracking writes. */
    SceneActorChase_ClearActorFlags(actor, 0x80);
    actor->base.animationDurationScale = 64;
    ActorStatus_ClearTrackingFlags(&actor->base.tracking, 0x18);
    SceneActorChase_ClearStatusFlags(actor, ROOM_ACTOR_STATUS_INTERACTING);
    SceneActorReaction_ResetRouteControl(actor, &group->common.control);
}

static inline void SceneActorKnockback_UpdateReaction(struct ChaseActor *actor, s32 counter)
{
    if (counter >= 30 && counter < 120) {
        if (Mod(counter, 30) < 15 - Div(counter, 10))
            SceneActorChase_SetReactionFlags(actor, 32);
    }
}

static inline void SceneActorKnockback_ResumeControl(struct ChaseActor *actor,
                                                     struct SceneActorChaseGroup *group)
{
    actor->base.attachmentTimer = 0;
    actor->base.reactionDirection = (Math_ShiftTowardZero(actor->base.body.direction, 5) + 7) & 7;
    /* Both recovery paths write this state before and after installing the control. */
    SceneActorChase_SetState(actor, 3, 1, 0);
    SceneActorChase_SetControl(actor, group->animationEndControl, 8);
    SceneActorChase_ClearWordFlags(&actor->base.statusFlags, 2);
    HalfwordFlags_Clear(&actor->base.motionFlags, 0x3A);
    SceneActorChase_SetState(actor, 3, 1, 0);
    actor->base.body.direction = ((actor->base.body.direction + 32) >> 6) << 6;
}

static inline void SceneActorKnockback_UpdateCollision(struct ChaseActor *actor)
{
    struct ContactCollider *collider = &actor->base.colliderA;

    if (ActorStatus_BodyFlags(actor, 0x40)) {
        collider->flags &= ~0x100;
    } else if (SceneActorChase_QueryMotionFlags(actor, 0x2016)) {
        collider->flags &= ~0x100;
    } else {
        collider->flags |= 0x100;
    }
}

#endif
