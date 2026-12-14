#include "scene/actor/scene_actor_drawable_flags.h"
#include "global.h"
#include "scene/motion/scene_actor_availability.h"
#include "scene/actor/scene_actor_reset.h"
#include "npc/manager/scene_actor_animation.h"
#include "scene/actor/scene_actor_reaction.h"
#include "scene/collision/scene_actor_delayed_response.h"
#include "player/player.h"
#include "scene/motion/scene_actor_chase.h"
#include "debug.h"
#include "scene/motion/scene_actor_displacement.h"
#include "scene/motion/scene_actor_stagger.h"
#include "scene/motion/scene_actor_knockback.h"
#include "scene/motion/scene_actor_chase_reaction.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "effects/particles/spark_particle.h"
#include "monsters/vorn/vorn.h"
#include "scene/motion/scene_actor_terrain.h"
#include "engine/engine.h"
#include "scene/collision/scene_actor_contact_response.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/motion/scene_actor_turn.h"
#include "scene/actor/scene_actor_init_actor.h"
#include "ui/hud/damage_number_display.h"

void Vorn_OnContactEvent(u8 *unused, struct ContactCollider *collider, struct ChaseActor *actor)
{
    int mask;
    u32 *flags;
    if ((SceneActor_ActionsBlocked(actor) == 0) && (collider->contactFlags & 0xF)) {
        actor->base.spottedObjectId = collider->collisionId;
        flags = &actor->base.statusFlags;
        mask = 0xFEFFFFFF;
        *flags &= mask;
    }
}

s32 Vorn_StealRandomItem(struct Vorn *);

void Vorn_BeginFleeWithItem(struct Vorn *, u32, const void *, u32);

void Vorn_OnGrabContact(struct ContactCollider *grab, struct ContactCollider *victim, struct Vorn *actor)
{
    struct Vorn *context = actor->chase.base.context;
    switch (Vorn_StealRandomItem(context)) {
        case 0:
            context->eatPending = 1;
        case 1:
            Vorn_BeginFleeWithItem(actor, 1, "vonact.c", 0x4a);
            break;
    }
}

void SceneActorReaction_HandleColliderContact(struct ContactCollider *, struct ContactCollider *,
                                              struct ChaseActor *);

void Vorn_OnCollisionResponse(struct ContactCollider *source, struct ContactCollider *destination,
                              struct ChaseActor *actor)
{
    SceneActorReaction_HandleColliderContact(source, destination, actor);
    if (actor->base.hitReactionFlags & 0x20)
        actor->base.hitReactionFlags |= 0x80000;
}

void Vorn_PlaceGrabCollider(struct ChaseActor *);

void Vorn_UpdateGrabSwing(struct ChaseActor *actor)
{
    struct Vorn *context = actor->base.context;
    struct SceneActorAnimationTileDrawable *drawable = actor->base.drawable;
    struct AnimSprite *tile = &drawable->tile;
    if (SceneActorReaction_TakePrepared(actor)) {
        actor->base.body.direction = (((actor->base.tracking.heading + 0x20) & 0xFF) >> 6) << 6;
        SceneActorAnimation_SelectDirectionalEntry((void *)actor, 5);
        context->grabTargetPosition = actor->base.tracking.target->position;
        Sound_PlaySong(0x1D0);
    }
    if ((u16)(tile->frameIndex - 3) <= 1) {
        Vorn_PlaceGrabCollider(actor);
        Collider_Refresh(&context->attackCollider);
    }
    if (actor->base.restart)
        actor->base.stepDone = 1;
}

void SceneActorAnimation_SelectDirectionalEntry(struct RoomActor *, s32);

void Vorn_EatStolenItem(struct Vorn *);

void Vorn_UpdateEating(struct ChaseActor *p)
{
    if (SceneActorReaction_TakePrepared(p))
        SceneActorAnimation_SelectDirectionalEntry(&p->base, 0xF);
    {
        struct SceneActorAnimationTileDrawable *drawable = p->base.drawable;
        struct AnimSprite *anim = &drawable->tile;
        if (anim->frameIndex == 3 && anim->elapsed == 0)
            Vorn_EatStolenItem(p->base.context);
    }
    if (p->base.restart)
        p->base.stepDone = 1;
}

void Vorn_ResetStateEntry(struct RoomActor *actor)
{
    SceneActorControl_TakeFlag(&actor->controlEntered);
}

void Vorn_PlayDelayedRestAnimation(struct ChaseActor *actor)
{
    struct Vorn *context = actor->base.context;
    if (SceneActorReaction_TakePrepared(actor))
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, 0);
    if (context->restAnimationDelay) {
        if (--context->restAnimationDelay == 0) {
            if (!(context->restAnimationCount & 1))
                SceneActorAnimation_SelectDirectionalEntry(&actor->base, 14);
            else
                SceneActorAnimation_SelectDirectionalEntryFlags(&actor->base, 14, 4);
        }
    } else if (actor->base.restart) {
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, 0);
        actor->base.stepDone = 1;
    }
}

void Vorn_BeginIdle(void *object)
{
    struct RoomActor *actor = object;
    if (actor->controlEntered)
        actor->controlEntered = 0;
    SceneActorAnimation_SelectDirectionalEntry(actor, 0);
}

u16 Route_GetCurrentPointFacing(void *);

void Anim_SetDurationScale(void *, u32);

void Anim_SetFrameDurationScale(void *, u32);

// confidence=low: aligns idle facing with the saved route direction after animation completion.

void Vorn_UpdateIdleFacing(struct ChaseActor *actor)
{
    u8 *group = (u8 *)&actor->base.body;
    void *route = &actor->group.homeRoute;
    u32 facing;
    u32 quadrant;
    if (SceneActorReaction_TakePrepared(actor)) {
        s32 direction;
        s32 facing;
        actor->base.body.direction = (((actor->base.body.direction + 0x60) >> 6) & 3) * 64 - 64;
        direction = ((actor->base.body.direction + 0x60) >> 6) & 3;
        if (actor->base.behavior != 20 && actor->base.behavior != 6 &&
            actor->base.behavior != 16 && !SceneActorContact_MotionFlags(actor, 0x4080)) {
            facing = ((Route_GetCurrentPointFacing(route) + 0x70) >> 5) & 7;
            actor->base.nextDirection = facing;
        } else
            facing = actor->base.nextDirection;
        if (direction == (facing >> 1)) {
            actor->base.stepDone = 1;
            SceneActorAnimation_SelectDirectionalEntry(&actor->base, 0);
            return;
        }
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, 0);
        actor->base.restart = 0;
    }
    SceneActorTurn_ApplyActorDuration(actor);
    if (actor->base.restart) {
        group[9] = (actor->base.nextDirection + 5) << 5;
        actor->base.stepDone = 1;
        facing = (actor->base.body.direction + 0x60) >> 6;
        quadrant = 3;
        quadrant &= facing;
        actor->base.body.direction = (quadrant << 6) - 64;
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, 0);
    }
}

void Vorn_OnReactionNoOp(void)
{
}

/* Vorn_OnUnusedNoOp: Empty neighboring callback with no known users; ownership is tentative */

void Vorn_OnUnusedNoOp(void)
{
}

s32 Math_Atan2(s32, s32);

void Sound_PlaySong(u32);

void Vorn_BeginEvade(void *, u32);

void Vorn_RunLastActorScript(struct Vorn *);

void Vorn_UpdateLastActorScript(struct ChaseActor *actor, s32 frame)
{
    if (SceneActorReaction_TakePrepared(actor)) {
        if (gPlayers[0])
            actor->base.body.direction =
                Math_Atan2(gPlayers[0]->body.position.x - actor->base.body.position.x,
                           gPlayers[0]->body.position.z - actor->base.body.position.z);
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, 0);
        actor->base.heightOffset = 80;
        Sound_PlaySong(0x1CF);
    }
    {
        u32 mask = 4;
        actor->base.statusFlags |= mask;
    }
    if (frame == 14) {
        actor->base.heightOffset = 140;
        Vorn_RunLastActorScript(actor->base.context);
    }
    if (frame > 60)
        Vorn_BeginEvade(actor, 1);
}

extern void ActorShadow_Disable(void *);

void Vorn_RestoreSavedState(struct ChaseActor *);

void Vorn_UpdateHiddenRecovery(struct ChaseActor *actor, s32 frame)
{
    if (SceneActorReaction_TakePrepared(actor)) {
        ActorStatus_SetDrawableFlags(actor, 1);
        ActorShadow_Disable(actor->base.shadow);
    } else if (frame > 0x1A) {
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, 9);
        SceneActorChase_SetControl(actor, Vorn_RestoreSavedState, 13);
    } else {
        actor->base.restart = 0;
    }
}

void ActorShadow_Enable(void *);

void SceneActor_ResetContextAnimation(struct Vorn *);

void SceneActorPalette_ClearCompletedTransitions(void);

/* Keep this byte predicate local; its address is not retained by the body. */

static inline u8 peek_flag(struct ChaseActor *actor)
{
    return actor->base.restart;
}

void Vorn_RestoreSavedState(struct ChaseActor *actor)
{
    s32 n;
    if (SceneActorReaction_TakePrepared(actor)) {
        ActorShadow_Enable(actor->base.shadow);
        ActorStatus_ClearDrawableFlags(actor, 1);
        SceneActorReaction_BeginRevival(&actor->base, 1);
    }
    if (!peek_flag(actor))
        return;
    SceneActor_ResetContextAnimation((struct Vorn *)actor);
    actor->base.behaviorFlags = actor->base.saved.behaviorFlags;
    actor->base.statusFlags = actor->base.saved.statusFlags;
    actor->base.body.direction = actor->base.saved.direction;
    actor->base.state = actor->base.saved.state;
    actor->base.phase = actor->base.saved.phase;
    actor->base.behavior = actor->base.saved.behavior;
    actor->base.target = (void *)actor->base.saved.control;
    actor->base.controlKind = actor->base.saved.kind;
    actor->base.placementFlags = actor->base.saved.motionFlags;
    actor->base.heightOffset = actor->base.saved.heightOffset;
    n = actor->base.defaultHealth;
    if (n <= 0)
        n = 0;
    actor->base.health = n;
    actor->base.reactionFlags = 0;
    actor->base.motionFlags = 0;
    actor->base.stepDone = 0;
    actor->base.stateEntered = 1;
    actor->base.controlEntered = 1;
    actor->base.restart = 0;
    actor->base.spottedObjectId = 0;
    actor->base.reactionDirection = 0;
    actor->base.animationDurationScale = 64;
    actor->base.hitAttributes = 0;
    actor->base.hitReactionFlags = 0;
    actor->base.hitOwners = 0;
    actor->base.hitResultFlags = 0;
    actor->base.field3CC = 0;
    actor->base.tracking.target = 0;
    SceneActorPalette_ClearCompletedTransitions();
}

void SceneActor_FacePositionXZ(void *, s32, s32);

void SceneActorReaction_ResumeSavedTarget(struct ChaseActor *actor, s32 frame)
{
    struct Vorn *context = actor->base.context;
    struct SceneActorChaseGroup *group = &actor->group;
    u16 *flags;
    s32 mask;
    if (SceneActorReaction_TakePrepared(actor)) {
        actor->base.restart = 1;
        SceneActorAnimation_SelectDirectionalEntry((void *)actor, 12);
        flags = &context->runFlags;
        mask = ~(VORN_RUN_EVADING | VORN_RUN_UPHILL);
        *flags &= mask;
    }
    if (frame > 60 && actor->base.restart) {
        u16 blocked;
        actor->base.stepDone = 1;
        blocked = SceneActorContact_MotionFlags(actor, 128);
        if (!blocked) {
            SceneActor_FacePositionXZ(&actor->base.body.id,
                                      ((struct ChaseRouteProbe *)group->route)->destination.x,
                                      ((struct ChaseRouteProbe *)group->route)->destination.z);
            SceneActorAnimation_SelectDirectionalEntry((void *)actor, 0);
            SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
            Chase_SetBehavior(actor, VORN_ACTION_ROUTE_COMPLETION);
            {
                u32 mask = 16;
                actor->base.behaviorFlags |= mask;
            }
        }
    }
}

u8 Skeleton_RerouteToTarget(void *);

u8 SceneActor_DispatchContextAction(void *, u32);

// confidence=low: after the action delay, restores a reaction or reroutes toward the player.

static inline u8 ContextFlags(struct Vorn *context, u32 mask)
{
    if (context->runFlags & mask)
        return 1;
    return 0;
}

static inline u16 ReactionFlagMask(u16 flag)
{
    return flag;
}

void Vorn_ResumeRouteAfterDelay(struct ChaseActor *actor, s32 frame)
{
    struct SceneActorChaseGroup *group = &actor->group;
    struct Vorn *context = actor->base.context;
    if (SceneActorReaction_TakePrepared(actor)) {
        DEBUG_PRINT();
    }
    actor->base.reactionFlags = (ReactionFlagMask(16)) | actor->base.reactionFlags;
    if (frame <= 18)
        return;
    actor->base.stepDone = 1;
    if (SceneActorContact_MotionFlags(actor, 2)) {
        u32 mask;
        Chase_SetState(actor, 3, 0, 0);
        SceneActorChase_SetControl(actor, group->contactControl, 7);
        mask = ~0x983;
        actor->base.reactionFlags = mask & actor->base.reactionFlags;
    } else if (ContextFlags(context, VORN_RUN_ANY_MODE))
        SceneActor_DispatchContextAction(context, 1);
    else {
        SceneActorChase_TrackPlayer(actor);
        {
            u32 mask = 16;
            actor->base.behaviorFlags |= mask;
        }
        group->destination->pad = 0;
        if (!Skeleton_RerouteToTarget(actor) &&
            !Chase_TryRoute(actor, group->route, &actor->base.body.position,
                            &actor->base.tracking.target->position)) {
            Callback_InvokeActor(actor, group->fallback);
            return;
        }
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        Chase_SetBehavior(actor, VORN_ACTION_ROUTE_COMPLETION);
        actor->base.animationDurationScale = 32;
    }
}

void Vorn_ResumeRouteAfterDelay(struct ChaseActor *, s32);

void Vorn_UpdateStaggerRecovery(struct ChaseActor *actor, s32 frame)
{
    struct Vorn *context = actor->base.context;
    struct SceneActorAnimationTileDrawable *drawable = actor->base.drawable;
    struct AnimSprite *tile = &drawable->tile;
    struct SceneActorChaseGroup *group = &actor->group;
    if (SceneActorReaction_TakePrepared(actor))
        SceneActorStagger_BeginRecoil(actor, 0x1CB, 0x12A);
    SceneActorStagger_EnableMovementEffects(actor);
    if (frame <= 17)
        tile->elapsed = 0;
    SceneActorStagger_UpdateSparks(actor, frame);
    if (!SceneActorDisplacement_Step(&actor->base) || !actor->base.restart)
        return;
    actor->base.stepDone = 1;
    ActorStatus_ClearMotionFlags(actor, 0x120);
    SceneActorChase_ClearActorFlags(actor, 0x80);
    if (actor->base.hitReactionFlags & 0x80000) {
        SceneActorChase_SetReactionFlags(actor, 2);
        return;
    }
    if (SceneActorChase_QueryMotionFlagComponent(actor, 8)) {
        SceneActorChase_SetState(actor, 3, 0, 0);
        SceneActorChase_SetControl(actor, Vorn_ResumeRouteAfterDelay, 20);
        ActorStatus_ClearMotionFlags(actor, 8);
        actor->base.animationDurationScale = 64;
    } else if (ContextFlags(context, VORN_RUN_ANY_MODE))
        SceneActor_DispatchContextAction(context, 1);
    else {
        SceneActorChase_TrackPlayer(actor);
        SceneActorChase_SetActorFlags(actor, 16);
        group->destination->pad = 0;
        if (!Skeleton_RerouteToTarget(actor) &&
            !SceneActorChase_TryRoute(actor, group->route, &actor->base.body.position,
                                      &actor->base.tracking.target->position)) {
            Callback_InvokeActor(actor, group->fallback);
            return;
        }
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        SceneActorChase_SetBehavior(actor, VORN_ACTION_ROUTE_COMPLETION);
        actor->base.animationDurationScale = 32;
    }
}

void Vorn_SelectRouteAwayFromTarget(void *);

static inline u8 Pending(struct Vorn *context, u16 **out)
{
    u32 mask = VORN_RUN_AT_REST;
    u16 *flags = &context->runFlags;
    u32 value = *flags & mask;
    *out = flags;
    if (value)
        return 1;
    return 0;
}

// confidence=low: waits for pursuit distance or timeout before restoring behavior 15.

void Vorn_UpdateFleeRest(struct ChaseActor *actor)
{
    struct Vorn *context = actor->base.context;
    u16 *flags;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        context->restTimer = 0;
    } else if (Pending(context, &flags)) {
        if (actor->base.tracking.distance <= 0x18FFF) {
            Vorn_SelectRouteAwayFromTarget(actor);
            {
                s32 mask = ~2;
                ((struct ChaseFlags40 *)flags)->bits &= mask;
            }
            Chase_SetState(actor, 0, 0, 15);
        } else {
            actor->base.body.direction = actor->base.tracking.heading;
            SceneActorAnimation_SelectDirectionalEntry((void *)actor, 0);
            ++context->restTimer;
            if (context->restTimer > 120) {
                Vorn_SelectRouteAwayFromTarget(actor);
                {
                    s32 mask = ~2;
                    ((struct ChaseFlags40 *)flags)->bits &= mask;
                }
                Chase_SetState(actor, 0, 0, 15);
                context->restTimer = 0;
            }
        }
    } else
        SceneActorAnimation_SelectDirectionalEntry((void *)actor, 1);
}

// confidence=low: tentative Vorn behavior inferred from context and neighboring callbacks.

// confidence=low: tentative Vorn behavior role.

// confidence=low: target distance controls approach, idle animation, and a delayed action.

void Vorn_BroadcastPosition(void *);

static inline u8 Vorn_TestNear(struct Vorn *p, u32 mask, u16 **out)
{
    u16 *field = (u16 *)&p->runFlags;
    u32 value = *field & mask;
    *out = field;
    if (value)
        return 1;
    return 0;
}

void Vorn_UpdateEvadeWatch(struct ChaseActor *actor)
{
    struct Vorn *context = actor->base.context;
    struct SceneActorChaseGroup *group = &context->chase.group;
    struct ContactPosition center;
    u16 *flags;
    if (SceneActorReaction_TakePrepared(actor))
        return;
    Vorn_BroadcastPosition(actor);
    if (actor->base.tracking.distance < 0x38400) {
        if (Vorn_TestNear(context, VORN_RUN_AT_REST, &flags)) {
            if (context->nearTimer > 40) {
                Vorn_SelectRouteAwayFromTarget(actor);
                Chase_SetBehavior(actor, VORN_ACTION_RUN_ROUTE);
                {
                    s32 mask = ~2;
                    mask &= *flags;
                    *flags = mask;
                }
                SceneActorAnimation_SelectDirectionalEntry((void *)actor, 1);
                context->nearTimer = 0;
            } else {
                context->nearTimer++;
                SceneActorAnimation_SelectDirectionalEntry((void *)actor, 0);
                actor->base.body.direction = actor->base.tracking.heading;
            }
        } else {
            if (actor->base.tracking.distance < 0x19000) {
                if (context->nearTimer > 30) {
                    Vorn_SelectRouteAwayFromTarget(actor);
                    Chase_SetBehavior(actor, VORN_ACTION_RUN_ROUTE);
                    {
                        s32 mask = ~2;
                        mask &= *flags;
                        *flags = mask;
                    }
                    SceneActorAnimation_SelectDirectionalEntry((void *)actor, 1);
                    context->nearTimer = 0;
                    return;
                }
                context->nearTimer++;
            }
            SceneActorAnimation_SelectDirectionalEntry((void *)actor, 1);
        }
    } else if (actor->base.tracking.distance > 0x90000) {
        if (!(Vorn_TestNear(context, VORN_RUN_AT_REST, &flags))) {
            SceneActorAnimation_SelectDirectionalEntry((void *)actor, 1);
            context->farTimer = 0;
        } else {
            if (context->farTimer <= 59) {
                actor->base.body.direction = actor->base.tracking.heading;
                SceneActorAnimation_SelectDirectionalEntry((void *)actor, 0);
                context->farTimer++;
            } else {
                if (!actor->base.tracking.target)
                    return;
                SceneActorTerrain_GetCenter(
                    Chase_CellIndex(actor->base.tracking.target->position.x >> 8,
                                    actor->base.tracking.target->position.z >> 8),
                    &center);
                if (!Chase_TryRoute(actor, group->route, &actor->base.body.position, &center)) {
                    Callback_InvokeActor(actor, group->fallback);
                    return;
                }
                SceneActorAnimation_SelectDirectionalEntry((void *)actor, 1);
                Chase_SetBehavior(actor, VORN_ACTION_RUN_ROUTE);
                {
                    s32 mask = ~2;
                    mask &= *flags;
                    *flags = mask;
                }
                context->farTimer = 0;
            }
        }
    } else {
        if (Vorn_TestNear(context, VORN_RUN_AT_REST, &flags)) {
            actor->base.body.direction = actor->base.tracking.heading;
            SceneActorAnimation_SelectDirectionalEntry((void *)actor, 0);
            if (context->farTimer > 60) {
                if (!actor->base.tracking.target)
                    return;
                SceneActorTerrain_GetCenter(
                    Chase_CellIndex(actor->base.tracking.target->position.x >> 8,
                                    actor->base.tracking.target->position.z >> 8),
                    &center);
                if (!Chase_TryRoute(actor, group->route, &actor->base.body.position, &center)) {
                    Callback_InvokeActor(actor, group->fallback);
                    return;
                }
                SceneActorAnimation_SelectDirectionalEntry((void *)actor, 1);
                Chase_SetBehavior(actor, VORN_ACTION_RUN_ROUTE);
                {
                    s32 mask = ~2;
                    mask &= *flags;
                    *flags = mask;
                }
                context->farTimer = 0;
            } else
                context->farTimer++;
        } else
            SceneActorAnimation_SelectDirectionalEntry((void *)actor, 1);
    }
}

static inline void SideStep_SetFlags(struct SceneActorReactionMotion *motion, u8 mask)
{
    motion->flags |= mask;
}

void Vorn_UpdateSideStep(struct ChaseActor *actor, s32 frame)
{
    struct Vorn *context = actor->base.context;
    if (SceneActorReaction_TakePrepared(actor)) {
        u32 flags;
        if (!context->axis) {
            flags = 1;
            actor->base.body.direction = 64;
            actor->base.tracking.destination = actor->base.body.position;
            actor->base.tracking.destination.x -= 160;
        } else {
            flags = 0;
            actor->base.body.direction = 64;
            actor->base.tracking.destination = actor->base.body.position;
            actor->base.tracking.destination.x += 160;
        }
        SceneActorAnimation_SelectEntryFlags((void *)actor, 16, flags);
    }
    SideStep_SetFlags((void *)&actor->base.tracking.target, 32);
    if (frame > context->sideStepDuration)
        actor->base.stepDone = 1;
}

void SceneActorAttachment_ReplaceResponseSlot(void *, u32, u32, u32);

void Vorn_SendMessage(void *);

u8 Vorn_HasStolenItem(void *);

void SceneBody_StartRoute(void *, void *, u32, u32, u32);

static inline void Vorn_SetTrackingFlags(struct SceneActorChaseTracking *tracking, u8 bits)
{
    tracking->flags = bits | tracking->flags;
}

static inline void Vorn_SetPaletteTimer(struct ChaseActor *actor, u32 value)
{
    actor->base.paletteTimer = value;
}

static inline void Vorn_StartRoute(struct ChaseActor *actor, struct SceneActorChaseGroup *group)
{
    SceneBody_StartRoute(&actor->base.body.id, &group->homeRoute, group->homeRoute.routeId,
                         group->homeRoute.parameterB, group->homeRoute.pointId);
}

static inline void Vorn_ClearContextFlags(u16 *flags, u32 bits)
{
    u32 mask = ~bits;
    *flags &= mask;
}

void Vorn_UpdateKnockback(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    s32 timer;
    if (SceneActorReaction_TakePrepared(actor)) {
        actor->base.body.direction = (((actor->base.body.direction + 32) >> 6) & 3) << 6;
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, 6);
        if (!SceneActorChase_StatusFlags(actor, 2)) {
            SceneActorAttachment_ReplaceResponseSlot(actor, 3, 0, MONSTER_CATEGORY_VORN);
            SceneActorChase_SetStatusFlags(actor, 2);
            Sound_PlaySong(0x1CC);
        }
        SceneActorKnockback_ResetMotion(actor, group);
        SceneActorChase_SetActorFlags(actor, 0x2000000);
        Vorn_SendMessage(actor);
    }
    Vorn_SetPaletteTimer(actor, 65);
    timer = (s16)actor->base.attachmentTimer;
    SceneActorKnockback_UpdateReaction(actor, timer);
    if (SceneActorDisplacement_Step(&actor->base) && timer <= 0) {
        SceneActorKnockback_ResumeControl(actor, group);
        Vorn_StartRoute(actor, group);
        SceneActorKnockback_UpdateCollision(actor);
        Vorn_ClearContextFlags(&((struct Vorn *)actor->base.context)->runFlags,
                               VORN_RUN_AT_REST | VORN_RUN_EVADING | VORN_RUN_UPHILL | VORN_RUN_RETREATING);
        if (Vorn_HasStolenItem(actor->base.context)) {
            Vorn_SetTrackingFlags(&actor->base.tracking, 8);
            SceneActorChase_SetActorFlags(actor, 0x80);
        }
    }
}

void SceneActorReaction_ResumeOrRunScript(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    if (SceneActorReaction_TakePrepared(actor))
        SceneActorAnimation_SelectDirectionalEntry((void *)actor, 7);
    if (actor->base.restart) {
        actor->base.stepDone = 1;
        SceneActorAnimation_SelectDirectionalEntry((void *)actor, 0);
        if (Vorn_HasStolenItem(actor->base.context)) {
            struct Vorn *context = actor->base.context;
            u16 *flags = &context->runFlags;
            s32 mask = ~(VORN_RUN_WITH_ITEM | VORN_RUN_AT_REST);
            *flags &= mask;
            Vorn_BeginFleeWithItem(actor, 1, "vonact.c", 0x367);
        } else {
            u32 mask = 16;
            actor->base.behaviorFlags |= mask;
            MonsterInit_SetState(actor, 3, 1, 0);
            SceneActorChase_SetControl(actor, group->routeResumeControl, 15);
        }
    }
}

void Vorn_ResumeReactionRoute(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    struct Vorn *context = actor->base.context;
    struct SceneActorChaseFlags16 *motion;
    u32 value;
    if (SceneActorReaction_TakePrepared(actor)) {
        actor->base.body.direction = (((actor->base.body.direction + 128) & 255) >> 6) << 6;
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, 0);
    }
    value = actor->base.statusFlags;
    if (!(value & 16))
        return;
    value &= ~4;
    actor->base.statusFlags = value;
    Vorn_SendMessage(actor);
    SceneActorAnimation_SelectDirectionalEntry(&actor->base, 0);
    motion = (struct SceneActorChaseFlags16 *)&actor->base.motionFlags;
    SceneActorChase_ClearFlagComponent(motion, 0x38);
    Vorn_StartRoute(actor, group);
    Vorn_ClearContextFlags(&context->runFlags, VORN_RUN_AT_REST | VORN_RUN_UPHILL);
    if (Vorn_HasStolenItem(context)) {
        Vorn_SetTrackingFlags(&actor->base.tracking, 8);
        SceneActorChase_SetActorFlags(actor, 0x80);
        Vorn_ClearContextFlags(&((struct Vorn *)actor->base.context)->runFlags, VORN_RUN_WITH_ITEM | VORN_RUN_AT_REST);
        Vorn_BeginFleeWithItem(actor, 1, "vonact.c", 0x39F);
    } else if (!SceneActor_DispatchContextAction(context, 1)) {
        struct SceneActorRegistryControl *control;
        Vorn_ClearContextFlags(&context->runFlags, VORN_RUN_AT_REST | VORN_RUN_EVADING | VORN_RUN_UPHILL | VORN_RUN_RETREATING);
        actor->base.animationDurationScale = 64;
        actor->group.common.gate.flags = 0;
        actor->group.common.gate.counter = 0;
        SceneActorChase_ClearFlagComponent(motion, 0x380);
        ActorStatus_ClearTrackingFlags(&actor->base.tracking, 0x18);
        control = &actor->group.common.control;
        if (SceneActorTurn_ActorFlags(actor, 0x200000)) {
            SceneActorChase_ClearWordFlags(&actor->base.statusFlags, ROOM_ACTOR_STATUS_INTERACTING);
            SceneActorChase_ClearFlagComponent(motion, 0x200);
            control->mode = 0;
            control->targetId = 0;
            control->timer = 0;
        }
        SceneActorChase_ClearFlagComponent(motion, 0x400);
        actor->group.turn.turnsRemaining = -1;
        SceneActorChase_SetActorFlags(actor, 16);
        SceneActorChase_SetState(actor, 3, 1, 0);
        SceneActorChase_SetControl(actor, group->routeResumeControl, 15);
    }
    actor->base.animationDurationScale = 64;
}

/* Vorn_UpdateHoldRange: tentative */

u8 SceneActor_IsFacingNearbyTarget(struct ChaseActor *);

void Vorn_SelectRetreatRoute(struct RoomActor *, u32);

s32 Callback_InvokeActor(void *, void *);

void Vorn_UpdateHoldRange(struct ChaseActor *actor)
{
    struct Vorn *context = actor->base.context;
    struct SceneActorChaseGroup *group = &actor->group;
    if (SceneActorReaction_TakePrepared(actor))
        SceneActorAnimation_SelectDirectionalEntry((void *)actor, 0);
    else if (actor->base.tracking.distance > context->maximumDistance ||
             actor->base.tracking.distance < context->minimumDistance) {
        Vorn_SelectRetreatRoute((void *)actor, 1);
    } else if (SceneActor_IsFacingNearbyTarget(actor)) {
        SceneActorAnimation_SelectDirectionalEntry((void *)actor, 0);
        if (!Chase_TryRoute(actor, group->route, &actor->base.body.position,
                            &actor->base.tracking.target->position))
            Callback_InvokeActor(actor, group->fallback);
        else {
            struct ChaseFlags40 *flags = (void *)&context->runFlags;
            s32 mask = ~0x40;
            flags->bits &= mask;
            Chase_SetBehavior(actor, VORN_ACTION_RETREAT_RUN);
        }
    }
}

static inline u8 ConsumeFlag(struct RoomActor *p)
{
    if (p->controlEntered) {
        p->controlEntered = 0;
        return 1;
    }
    return 0;
}

static inline u8 RetreatArrived(struct Vorn *p)
{
    u32 mask = VORN_RUN_RETREAT_ARRIVED;
    if (p->runFlags & mask)
        return 1;
    return 0;
}

static inline s32 RandomByte(void)
{
    u32 offset;
    u32 *index = &gRandomIndex;
    u32 next = *index + 1;
    *index = next & 1023;
    offset = *index * 2;
    return *(const u8 *)(offset + RANDOM_TABLE_ADDR);
}

void SceneActorPhase_SelectLinkedAnimation(struct RoomActor *actor)
{
    struct Vorn *vorn = actor->context;
    if (!ConsumeFlag(actor)) {
        if (RetreatArrived(vorn)) {
            if (actor->tracking.distance > vorn->maximumDistance) {
                u32 state = 0x17;
                actor->state = 0;
                actor->phase = 0;
                actor->behavior = state;
                actor->stateTimer = 0;
                actor->stateEntered = 1;
                actor->nextDirection = (DamageNumber_ProjectScale(actor->tracking.heading) + 3) & 7;
            } else {
                if (RandomByte() <= 0x1f)
                    Vorn_SelectRetreatRoute(actor, 1);
                else
                    SceneActorAnimation_SelectDirectionalEntry(actor, 0);
            }
        } else
            SceneActorAnimation_SelectDirectionalEntry(actor, 1);
    }
}

// confidence=low: restores a saved patrol destination and delayed command.

// confidence=low: tentative Vorn behavior role recovered from the surrounding callbacks.

static inline u8 Vorn_GetRestorableMotion(struct SceneActorReactionMotion *m, u32 mask,
                                          struct SceneActorReactionMotion **saved)
{
    u32 bits = m->flags & mask;
    *saved = m;
    if (bits)
        return 1;
    return 0;
}

s32 Vorn_TryRestorePatrolRoute(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    struct Vorn *context = actor->base.context;
    struct SceneActorReactionMotion *savedMotion;
    struct ContactPosition *destination;
    struct SceneActorRegistryRoute *route;
    s32 mask;
    struct SceneActorRegistryControl *control;
    u32 restoreBits;
    u32 *flags;
    u32 k2;
    if (((!SceneActorTurn_ActorFlags(actor, 0x400000)) ||
         (!SceneActorTurn_ActorFlags(actor, 0x200000))) ||
        (!Vorn_GetRestorableMotion((void *)(&actor->base.tracking.target), 1, &savedMotion)))
        return 0;
    MonsterInit_SetBehaviorFlags(actor, 0x100);
    actor->base.animationDurationScale = 64;
    SceneActorAnimation_SelectDirectionalEntry((void *)actor, 0);
    Chase_SetState(actor, 3, 1, 0);
    SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAfterDelay, 14);
    MonsterInit_SetBehaviorFlags(actor, 16);
    SceneActorDelay_Prepare(&group->response, actor->base.onStanding, 9, 30);
    destination = group->destination;
    route = &group->homeRoute;
    destination->x = route->point->x;
    destination->z = route->point->z;
    destination->y = Chase_Height(destination);
    (group->destination)->pad = 1;
    actor->base.animationDurationScale = 64;
    actor->group.common.gate.flags = 0;
    actor->group.common.gate.counter = 0;
    Chase_ClearBits(&actor->base.motionFlags, 0x380);
    mask = ~0x18;
    savedMotion->flags &= mask;
    control = &actor->group.common.control;
    restoreBits = SceneActorTurn_ActorFlags(actor, 0x200000);
    flags = &actor->base.statusFlags;
    if (restoreBits) {
        k2 = ROOM_ACTOR_STATUS_INTERACTING;
        *flags &= ~k2;
        Chase_ClearBits(&actor->base.motionFlags, 0x200);
        control->mode = 0;
        control->targetId = 0;
        control->timer = 0;
    }
    Chase_ClearBits(&actor->base.motionFlags, 0x400);
    actor->group.turn.turnsRemaining = 0xFF;
    Chase_ClearBits(&actor->base.motionFlags, 0x1000);
    context->runFlags = 0;
    context->fleeCooldown = 0;
    context->evadeCooldown = 0;
    {
        s32 mask = ~4;
        *flags &= mask;
    }
    Vorn_SendMessage(actor);
    return 1;
}
