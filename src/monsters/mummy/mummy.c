#include "global.h"
#include "scene/motion/scene_actor_availability.h"
#include "scene/actor/scene_actor_reset.h"
#include "monsters/mummy/mummy.h"
#include "npc/manager/scene_actor_animation.h"
#include "scene/motion/scene_actor_chase_reaction.h"
#include "scene/actor/scene_actor_reaction.h"
#include "scene/motion/scene_actor_turn.h"
#include "scene/motion/scene_actor_route.h"
#include "engine/video/display_sequence.h"
#include "scene/motion/scene_actor_chase.h"
#include "scene/motion/scene_actor_chase_shared.h"

/* Records attack contacts and queues a timed reaction (tentative). */

void *SceneActorContacts_FindObjectById(u16);

static inline u8 Mummy_LoadContactLatch(struct Mummy *state, u16 **saved, u32 mask)
{
    u16 *p = &state->flags;
    u32 v = *p & mask;
    *saved = p;
    if (v)
        return 1;
    return 0;
}

static inline u32 Mummy_ResponseAddress(u32 k_, void *base)
{
    return (u32)base + k_;
}

void Mummy_OnAttackCollision(u8 *unused, struct ContactCollider *obj, u8 *input)
{
    struct ChaseActor *base = (void *)input;
    struct Mummy *state = base->base.context;
    if (SceneActor_ActionsBlocked((struct ChaseActor *)input))
        return;
    if (((u16)(obj->contactFlags - 1)) <= 7) {
        u16 *flags;
        if (!Mummy_LoadContactLatch(state, &flags, MUMMY_FLAG_ENGAGED_WALL_PLAYER) &&
            SceneActorChase_Bits32(&((struct Player *)obj->owner)->statusFlags, 8))
            return;
        {
            u32 mask = ~MUMMY_FLAG_ENGAGED_WALL_PLAYER;
            *flags &= mask;
        }
        if ((!SceneActor_ActionsBlocked((struct ChaseActor *)input)) && (obj->contactFlags & 15)) {
            ((struct ChaseActor *)input)->base.spottedObjectId = obj->collisionId;
            SceneActorChase_ClearWordFlags(&((struct ChaseActor *)input)->base.statusFlags,
                                           ROOM_ACTOR_STATUS_INTERACTING);
        }
        base->base.tracking.target = SceneActorContacts_FindObjectById(base->base.spottedObjectId);
        obj->responseFlags |= 1;
        if ((!(*((u16 *)Mummy_ResponseAddress(
                (u32) & ((struct ChaseActor *)0)->base.colliderA.responseValue, base)))) &&
            SceneActorChase_Bits32(&((struct Player *)obj->owner)->statusFlags, 0x200)) {
            base->base.hitOwners = 1;
            base->base.hitReactionFlags = 4;
            base->base.hitAttributes = 0;
            {
                (&base->base.colliderA)->cost = 1;
            }
            base->base.reactionSoundVariant = base->base.colliderA.cost;
            base->base.colliderA.responseParameter = 1;
            base->base.colliderA.responseValue = 30;
            base->base.hitResultFlags = 4;
        }
    } else if ((!SceneActor_ActionsBlocked((struct ChaseActor *)input)) &&
               (obj->contactFlags & 15)) {
        ((struct ChaseActor *)input)->base.spottedObjectId = obj->collisionId;
        SceneActorChase_ClearWordFlags(&((struct ChaseActor *)input)->base.statusFlags,
                                       ROOM_ACTOR_STATUS_INTERACTING);
    }
}

void SceneActorReaction_HandleColliderContact(void *, void *, void *);

void Mummy_OnBodyCollision(void *source, void *destination, void *actor)
{
    SceneActorReaction_HandleColliderContact(source, destination, actor);
}

void Mummy_ThrowBombVolley(struct ChaseActor *);

void Mummy_UpdateBombThrow(struct ChaseActor *actor)
{
    struct Mummy *state = actor->base.context;
    struct SceneActorAnimationSequenceDrawable *drawable = actor->base.drawable;
    struct DisplaySequenceState *sequence = &drawable->sequence;
    if (SceneActorReaction_TakePrepared(actor)) {
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, MUMMY_ANIM_ATTACK);
        SceneActorChase_SetMotionFlags(actor, 0x100);
    }
    if (sequence->index > 2) {
        if (sequence->index == 4 && sequence->elapsed == 0)
            Mummy_ThrowBombVolley(actor);
    }
    if (actor->base.restart) {
        state->bombWait = state->bombFuse;
        state->bombCooldown = state->bombFuse + 30;
        actor->base.stepDone = 1;
    }
}

void Mummy_OnUnusedState(void)
{
}

void Actor_InitLaunchVelocity(struct ChaseActor *);

s32 Math_Atan2(s32, s32);

void Mummy_UpdateLeap(struct ChaseActor *actor)
{
    struct SceneActorBody *body = &actor->base.body;
    struct SceneActorAnimationSequenceDrawable *drawable = actor->base.drawable;
    struct DisplaySequenceState *sequence = &drawable->sequence;
    if (SceneActorReaction_TakePrepared(actor)) {
        Actor_InitLaunchVelocity(actor);
        body->direction = Math_Atan2(actor->base.secondaryMotion.x, actor->base.secondaryMotion.z);
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, MUMMY_ANIM_ATTACK);
        SceneActorChase_SetMotionFlags(actor, 0x100);
    }
    if (sequence->index > 2) {
        if (sequence->index == 4 && sequence->elapsed == 0)
            Sound_PlaySong(0x101);
    }
    if (SceneActorChase_StatusFlags(actor, 0x10)) {
        SceneActorChase_ClearMotionFlagComponent(actor, 0x100);
        actor->base.stepDone = 1;
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, MUMMY_ANIM_IDLE);
    } else {
        SceneActorChase_SetActorFlags(actor, 0x2000);
    }
}

void SceneActorAttachment_ReplaceResponseSlot(void *, u32, u32, u32);

void SceneActorAnimation_SelectDirectionalEntry(struct RoomActor *, s32);

void Mummy_UpdateWalking(struct ChaseActor *actor)
{
    if (SceneActorReaction_TakePrepared(actor))
        SceneActorAttachment_ReplaceResponseSlot(actor, 0, 0x7F, 0);
    SceneActorAnimation_SelectDirectionalEntry(&actor->base, MUMMY_ANIM_WALK);
}

void Mummy_UpdateIdle(struct ChaseActor *actor)
{
    if (actor->base.controlEntered)
        actor->base.controlEntered = 0;
    SceneActorAnimation_SelectDirectionalEntry(&actor->base, MUMMY_ANIM_IDLE);
}

u32 Route_GetCurrentPointFacing(struct SceneActorRouteCursor *cursor);

/* Turn toward the route-facing octant, then restore the waiting controller. */

void Mummy_TurnTowardRoute(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group;
    struct SceneActorBody *motion = &actor->base.body;
    struct DisplaySequenceState *sequence =
        &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence;
    u16 *motionFlags;
    u8 prepared;
    s32 direction, target, delta;

    group = &actor->group;
    prepared = SceneActorReaction_TakePrepared(actor);
    motionFlags = &actor->base.motionFlags;
    if (prepared) {
        motion->direction = (SceneActorTurn_Cardinal(motion->direction) << 6) - 0x40;
        direction = SceneActorTurn_Cardinal(motion->direction);
        if (actor->base.behavior != MUMMY_ACTION_RETURN_ENTRY && !(SceneActorTurn_Flags(motionFlags, 0x480))) {
            target = (((u16)Route_GetCurrentPointFacing(motion->currentRoute) + 0x70) >> 5) & 7;
            actor->base.nextDirection = target;
        } else {
            target = actor->base.nextDirection;
        }
        if (direction == (target >> 1)) {
            actor->base.stepDone = 1;
            if (SceneActorTurn_Flags(motionFlags, 0x400)) {
                SceneActorAnimation_SelectDirectionalEntry(&actor->base, MUMMY_ANIM_IDLE);
                SceneActorChase_SetState(actor, 3, 1, 0);
                SceneActorChase_SetControl(actor, group->turnControl, 0x1B);
            } else {
                SceneActorAnimation_SelectDirectionalEntry(&actor->base, MUMMY_ANIM_IDLE);
            }
            return;
        }
        actor->base.nextDirection = target;
        switch (direction) {
            case 0:
                if ((u32)(target - 2) <= 3) {
                    SceneActorTurn_SelectAnimation(actor, 2, 1, 0);
                    SceneActorChase_SetActorFlags(actor, 0x10000);
                } else {
                    SceneActorTurn_SelectAnimation(actor, 2, 0, 0);
                    SceneActorChase_ClearWordFlags(&actor->base.behaviorFlags, 0x10000);
                }
                break;
            case 1:
                if ((u32)(target - 4) <= 3) {
                    SceneActorTurn_SelectAnimation(actor, 2, 2, 0);
                    SceneActorChase_SetActorFlags(actor, 0x10000);
                } else {
                    SceneActorTurn_SelectAnimation(actor, 2, 1, 4);
                    SceneActorChase_ClearWordFlags(&actor->base.behaviorFlags, 0x10000);
                }
                break;
            case 2:
                if ((u32)(target - 2) > 3) {
                    SceneActorTurn_SelectAnimation(actor, 2, 1, 5);
                    SceneActorChase_SetActorFlags(actor, 0x10000);
                } else {
                    SceneActorTurn_SelectAnimation(actor, 2, 2, 4);
                    SceneActorChase_ClearWordFlags(&actor->base.behaviorFlags, 0x10000);
                }
                break;
            case 3:
                if ((u32)target <= 3) {
                    SceneActorTurn_SelectAnimation(actor, 2, 0, 4);
                    SceneActorChase_SetActorFlags(actor, 0x10000);
                } else {
                    SceneActorTurn_SelectAnimation(actor, 2, 1, 1);
                    SceneActorChase_ClearWordFlags(&actor->base.behaviorFlags, 0x10000);
                }
                break;
        }
        actor->base.restart = 0;
    }
    if (sequence->elapsed == 0) {
        s32 targetDirection = SceneActorTurn_OctantDirection(actor->base.nextDirection);
        s32 difference = motion->direction - targetDirection;
        if (difference < 0)
            difference = -difference;
        if (difference <= 0x15)
            motion->direction = targetDirection;
        else if (SceneActorTurn_ActorFlags(actor, 0x10000))
            motion->direction += 0x15;
        else
            motion->direction -= 0x15;
    }
    SceneActorTurn_ApplyDuration(actor, motionFlags);
    if (actor->base.restart) {
        s32 current = ((motion->direction + 0x70) >> 5) & 7;
        delta = actor->base.nextDirection - current;
        if (delta < 0)
            delta = -delta;
        if (delta <= 0) {
            actor->base.stepDone = 1;
            actor->base.body.direction =
                (SceneActorTurn_Cardinal(actor->base.body.direction) << 6) - 0x40;
            SceneActorAnimation_SelectDirectionalEntry(&actor->base, MUMMY_ANIM_IDLE);
            if (SceneActorTurn_Flags(motionFlags, 0x400)) {
                SceneActorChase_SetState(actor, 3, 1, 0);
                SceneActorChase_SetControl(actor, group->turnControl, 0x1B);
            }
        } else {
            SceneActorChase_SetControl(actor, actor->base.onEntry, 2);
        }
    }
}

void Mummy_ResetMotionState(void *);

void Mummy_ResumeSavedRouteAfterAnimation(void *);

static inline void StoreHalf(struct ChaseActor *a, u32 v)
{
    u32 value = v;
    a->base.paletteTimer = value;
}

// confidence=low: waits for the recovery timer before restoring route animation.

void Mummy_UpdateRecoveryWait(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    if (SceneActorReaction_TakePrepared(actor)) {
        SceneActorAttachment_ReplaceResponseSlot(actor, 0, 127, 0);
        SceneActorAttachment_ReplaceResponseSlot(actor, 1, 127, 0);
        SceneActorAttachment_ReplaceResponseSlot(actor, 3, 127, 0);
        SceneActorChase_SetMotionFlags(actor, 16);
    }
    SceneActorAnimation_SelectDirectionalEntry((void *)actor, MUMMY_ANIM_WALK);
    actor->base.animationDurationScale = Div(64, 6);
    if (!group->burnTimer) {
        actor->base.stepDone = 1;
        SceneActorAnimation_SelectDirectionalEntry((void *)actor, MUMMY_ANIM_BURN_END);
        Mummy_ResetMotionState(actor);
        StoreHalf(actor, 64);
        Chase_SetState(actor, 3, 0, 0);
        SceneActorChase_SetControl(actor, Mummy_ResumeSavedRouteAfterAnimation, 0x13);
        SceneActorChase_ClearMotionFlagComponent(actor, 0x30);
        SceneActorChase_SetActorFlags(actor, 16);
        actor->base.animationDurationScale = 64;
    }
}
