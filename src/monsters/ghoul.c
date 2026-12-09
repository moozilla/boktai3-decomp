#include "scene/motion/scene_actor_availability.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/collision/contact_actor.h"
#include "monsters/ghoul.h"
#include "scene/motion/scene_actor_turn.h"
#include "scene/actor/scene_actor_init_actor.h"
#include "scene/actor/scene_actor_status.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "monsters/ghoul_disc.h"
#include "scene/motion/scene_actor_terrain.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "monsters/scene_actor_chase_step.h"
#include "monsters/scene_actor_init_primitives.h"
#include "engine/video/display_sequence.h"
#include "scene/motion/scene_actor_chase_reaction.h"
#include "global.h"
#include "scene/collision/scene_actor_restoration.h"
#include "scene/collision/scene_actor_delayed_response.h"
#include "scene/actor/scene_actor_reset.h"
#include "scene/actor/scene_actor_control_motion.h"
#include "npc/manager/scene_actor_animation.h"
#include "engine/video/display_sequence_inline.h"
#include "scene/motion/scene_actor_route.h"
#include "engine/engine_globals.h"
#include "scene/motion/scene_actor_chase_types.h"
#include "scene/actor/scene_actor_registry.h"
#include "scene/actor/scene_actor_placement.h"
#include "scene/actor/scene_actor_init_dispatch.h"
#include "monsters/scene_actor_init_group.h"
#include "engine/video/render.h"
#include "monsters/scene_actor_init_graphics.h"
#include "monsters/scene_actor_init_body.h"
#include "scene/motion/scene_actor_chase.h"

// confidence=low: animation-three state eases stored displacement into motion until animation completion.

static inline u32 Ghoul_RandomEffectVariant(void)
{
    u32 index = (gRandomIndex + 1) & 1023;
    u32 v;
    gRandomIndex = index;
    index *= 2;
    v = *(const u16 *)(index + (u32)RANDOM_TABLE_ADDR);
    v &= 3;
    return v + 1;
}

static inline s32 Ghoul_QuarterDisplacement(s32 value)
{
    s32 result;
    if (value >= 0)
        result = value >> 2;
    else
        result = -((-value) >> 2);
    return result;
}

static inline u8 Ghoul_DisplacementStopped(s32 x, s32 z)
{
    if (!x && !z)
        return 1;
    return 0;
}

void Ghoul_UpdateDisplacementRecovery(struct ChaseActor *actor, s32 frame)
{
    struct DisplaySequenceState *anim =
        &((struct SceneActorControlMotionDrawable *)actor->base.drawable)->sequence;
    struct ContactPackedVector range;
    s16 *x, *z;
    s32 dx, dz;
    if (SceneActorControl_TakeFlag(&actor->base.field2B2)) {
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, 3);
        Sound_PlaySong(0xD4);
        if (SceneActorChase_QueryMotionFlags(actor, 8))
            Sound_PlaySong(0x12A);
        actor->base.restart = 0;
    }
    SceneActorChase_SetActorFlags(actor, 0x2000);
    if (frame <= 17 && anim->index == 0 && anim->elapsed == (anim->duration != 0) &&
        anim->duration != 1)
        anim->elapsed = 0;
    if (Mod(frame, 12) == 0 && SceneActorChase_QueryMotionFlags(actor, 8)) {
        range.x = 60;
        range.y = 60;
        range.z = 40;
        SparkParticle_Spawn(&actor->base.body.position, Ghoul_RandomEffectVariant(), &range,
                            actor->base.body.direction + 128, 10, 6, 2, 2);
    }
    {
        s32 difference = actor->base.reactionStart.x - actor->base.reactionEnd.x;
        x = &actor->base.reactionEnd.x;
        dx = Ghoul_QuarterDisplacement(difference);
    }
    {
        s32 difference = actor->base.reactionStart.z - actor->base.reactionEnd.z;
        z = &actor->base.reactionEnd.z;
        dz = Ghoul_QuarterDisplacement(difference);
    }
    if (dx > 200)
        dx = 200;
    else if (dx < -200)
        dx = -200;
    if (dz > 200)
        dz = 200;
    else if (dz < -200)
        dz = -200;
    actor->base.body.motion.x += dx;
    actor->base.body.motion.z += dz;
    *x += dx;
    *z += dz;
    if (Ghoul_DisplacementStopped(dx, dz) && actor->base.restart)
        actor->base.stepDone = 1;
}

u8 SceneActorTerrain_CanTraverseCell(u32, u32, u32, u32);

void SunDiscPool_SpawnDisc(const struct ContactPosition *, const struct ContactPosition *, s32, s32,
                           u32, s32, u32, s32, s32);

void Ghoul_UpdateDiscThrow(struct ChaseActor *actor)
{
    struct Ghoul *context = actor->base.context;
    struct DisplaySequenceState *sequence =
        &((struct SceneActorControlMotionDrawable *)actor->base.drawable)->sequence;
    if (SceneActorControl_TakeFlag(&actor->base.field2B2))
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, 5);
    if (sequence->index == 5 && sequence->elapsed == 0) {
        s32 delta =
            actor->base.body.direction - ((((actor->base.body.direction + 32) & 255) >> 6) << 6);
        struct ContactPosition origin;
        if (delta > 128)
            delta -= 256;
        else if (delta < -128)
            delta += 256;
        if (Ghoul_Abs(delta) < 32) {
            context->discTargets[1] = actor->base.tracking.target->position;
        } else {
            SceneActorTerrain_GetCenter(Ghoul_ForwardCell(actor, 1), &context->discTargets[1]);
            switch (delta = Ghoul_QuarterDirection(actor->base.body.direction + 32) & 3) {
                case 0:
                    context->discTargets[1].x += 127;
                    context->discTargets[1].z = actor->base.body.position.z;
                    break;
                case 1:
                    context->discTargets[1].x = actor->base.body.position.x;
                    context->discTargets[1].z += 127;
                    break;
                case 2:
                    context->discTargets[1].x -= 127;
                    context->discTargets[1].z = actor->base.body.position.z;
                    break;
                case 3:
                    context->discTargets[1].x = actor->base.body.position.x;
                    context->discTargets[1].z -= 127;
                    break;
            }
            {
                struct ContactPosition *position = &context->discTargets[1];
                context->discTargets[1].y =
                    SceneActorChase_HeightAt(MonsterInit_CellIndex(position), position);
            }
        }
        origin = actor->base.body.position;
        origin.y += 220;
        {
            u32 first = actor->base.attacks.first[1];
            u32 second = actor->base.attacks.second[1];
            u32 flags = actor->base.attacks.flags[1];
            u32 parameter = actor->base.attacks.parameter[1];
            SunDiscPool_SpawnDisc(&origin, &context->discTargets[1], first, second, flags,
                                  parameter, context->discKind, 30, -20);
        }
        Sound_PlaySong(0xD6);
    }
    if (actor->base.restart)
        actor->base.stepDone = 1;
}

void SceneActorAttachment_ReplaceResponseSlot(u8 *, u32, u32, u32);

void SceneActorBehavior_CallActionScript(u8 *);

void Ghoul_UpdateScriptedAction(struct ChaseActor *actor)
{
    struct Ghoul *control = actor->base.context;
    if (SceneActorControl_TakeFlag(&actor->base.field2B1)) {
        u16 *h;
        SceneActorChase_SetControl(actor, SceneActorReaction_PlayAnimationBUntilComplete, 10);
        actor->base.body.direction = actor->base.tracking.heading;
        SceneActorAttachment_ReplaceResponseSlot((u8 *)actor, 0, 0, actor->base.category);
        SceneActorBehavior_CallActionScript((u8 *)actor);
        h = &actor->group.common.gate.flags;
        {
            u32 flag = 4;
            flag |= *h;
            *h = flag;
        }
        {
            u32 flag = 0x80;
            flag |= actor->base.motionFlags;
            actor->base.motionFlags = flag;
        }
        actor->group.common.gate.counter = actor->group.common.gate.duration;
    }
    if (actor->base.stepDone) {
        Ghoul_EnterIdleControl(actor);
        {
            u32 flag = 4;
            flag |= control->discFlags;
            control->discFlags = flag;
        }
    } else {
        ++actor->base.counter2AC;
    }
}

void SceneActorControl_OnIdle(u8 *);

/* Queue pursuit, a home route, or the short waiting response after the delay. */

void Ghoul_ResumeDelayedChase(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    SceneActorControl_TakeStateEntry(actor);
    if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque))
        return;
    if (SceneActorReaction_BeginContactResponse(actor))
        return;
    if (!((s32)actor->base.counter2AC <= 60)) {
        SceneActorAttachment_ReplaceResponseSlot((u8 *)actor, 0, 2, actor->base.category);
        SceneActorChase_SetState(actor, 3, 1, 0);
        SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAfterDelay, 14);
        if (SceneActorChase_MotionFlags(actor, 0x80)) {
            SceneActorDelay_Prepare((void *)&group->saved, group->common.gate.control, 12, 30);
            SceneActorChase_Arrive(actor);
        } else if (ActorStatus_BehaviorFlags(actor, 0x10)) {
            SceneActorDelay_Prepare((void *)&group->saved, actor->base.onAlternateEntry, 7, 30);
            SceneActorChase_SnapToRoute(group->destination, &group->homeRoute);
            if (!SceneActorChase_TryRoute(actor, group->route, &actor->base.body.position,
                                          group->destination)) {
                SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0);
                SceneActorChase_SetState(actor, 3, 0, 0);
            } else
                group->destination->pad = 1;
        } else {
            SceneActorDelay_Prepare((void *)&group->saved, actor->base.onAlternateEntry, 2, 30);
            actor->base.field2C2 = 64;
        }
        return;
    }
    actor->base.counter2AC++;
}

static const u8 sSourceFileBokucomC[] = {
    0x62, 0x6F, 0x6B, 0x75, 0x63, 0x6F, 0x6D, 0x2E, 0x63, 0,    0,    0,    0x2E, 0x2E, 0x2F, 0x73,
    0x79, 0x73, 0x74, 0x65, 0x6D, 0x2F, 0x65, 0x6E, 0x65, 0x65, 0x78, 0x69, 0x6E, 0x2E, 0x68, 0,
    0x2E, 0x2E, 0x2F, 0x73, 0x79, 0x73, 0x74, 0x65, 0x6D, 0x2F, 0x65, 0x6E, 0x65, 0x65, 0x78, 0x69,
    0x6E, 0x2E, 0x68, 0,    0x2E, 0x2E, 0x2F, 0x73, 0x79, 0x73, 0x74, 0x65, 0x6D, 0x2F, 0x65, 0x6E,
    0x65, 0x65, 0x78, 0x69, 0x6E, 0x2E, 0x68, 0,    0x14, 0xB7, 3,    4,    0x2E, 0x2E, 0x2F, 0x73,
    0x79, 0x73, 0x74, 0x65, 0x6D, 0x2F, 0x65, 0x6E, 0x65, 0x65, 0x78, 0x69, 0x6E, 0x2E, 0x68, 0,
    0x2E, 0x2E, 0x2F, 0x73, 0x79, 0x73, 0x74, 0x65, 0x6D, 0x2F, 0x65, 0x6E, 0x65, 0x65, 0x78, 0x69,
    0x6E, 0x2E, 0x68, 0,    0x2E, 0x2E, 0x2F, 0x73, 0x79, 0x73, 0x74, 0x65, 0x6D, 0x2F, 0x65, 0x6E,
    0x65, 0x65, 0x78, 0x69, 0x6E, 0x2E, 0x68, 0,    0x2E, 0x2E, 0x2F, 0x73, 0x79, 0x73, 0x74, 0x65,
    0x6D, 0x2F, 0x65, 0x6E, 0x65, 0x65, 0x78, 0x69, 0x6E, 0x2E, 0x68, 0,    0x2E, 0x2E, 0x2F, 0x73,
    0x79, 0x73, 0x74, 0x65, 0x6D, 0x2F, 0x65, 0x6E, 0x65, 0x65, 0x78, 0x69, 0x6E, 0x2E, 0x68, 0,
    0x76, 0x6F, 0x6E, 0x61, 0x63, 0x74, 0x2E, 0x63, 0,    0,    0,    0,    0x76, 0x6F, 0x6E, 0x66,
    0x69, 0x6E, 0x64, 0x2E, 0x63, 0,    0,    0,    0x76, 0x6F, 0x6E, 0x74, 0x68, 0x6B, 0x2E, 0x63,
    0,    0,    0,    0,    0x76, 0x6F, 0x6E, 0x63, 0x6F, 0x6D, 0x2E, 0x63, 0,    0,    0,    0,
    0x2E, 0x2E, 0x2F, 0x73, 0x79, 0x73, 0x74, 0x65, 0x6D, 0x2F, 0x65, 0x6E, 0x65, 0x65, 0x78, 0x69,
    0x6E, 0x2E, 0x68, 0};
static void *sGhoulAltBehaviorHandlers[] = {
    Ghoul_UpdateScriptedAction,
    Ghoul_ResumeDelayedChase,
};

void Ghoul_SetBehaviorHandlers(struct ChaseActor *actor)
{
    actor->base.alternateBehaviorCallbacks = sGhoulAltBehaviorHandlers;
}

u8 SceneActorReaction_IsRangeReady(struct ChaseActor *);

void Bat_UpdateProbeReaction(void);

void Anim_SetDurationScale(void *, u32);

void Anim_SetFrameDurationScale(void *, u32);

u32 NavMesh_ConsumeProbeEvent(void *);

u8 SceneActorBehavior_RequestDescriptorTurn(void *, void *, u32, u32, s32);

u8 SceneActorBehavior_AccelerateTowardDescriptor(void *, void *, u32, u32, s32);

static inline void Ghoul_ClearPendingRoute(u16 *flags)
{
    u32 mask = ~1;
    *flags &= mask;
}

void Ghoul_UpdateProbeApproach(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    struct Ghoul *control = actor->base.context;
    s32 speed;
    u16 *scale;

    if (SceneActorControl_TakeFlag(&actor->base.field2B1)) {
        SceneActorChase_SetControl(actor, Bat_UpdateProbeReaction, 0x24);
    }
    if (!control->discCooldown) {
        if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque)) {
            Ghoul_ClearPendingRoute(&control->discFlags);
            return;
        }
        if (SceneActorReaction_BeginContactResponse(actor)) {
            Ghoul_ClearPendingRoute(&control->discFlags);
            return;
        }
    }
    speed = Callback_InvokeActor(actor, actor->base.animationQuery.opaque);
    actor->base.field2C2 = Div(GHOUL_STEP_UNIT, GHOUL_PROBE_APPROACH_STEP_DIVISOR);
    scale = SceneActorChase_PrepareAnimationScale(actor, 0xA02F);
    if (actor->base.drawableKind == 0)
        Anim_SetDurationScale(
            &((struct SceneActorControlMotionDrawable *)actor->base.drawable)->sequence, *scale);
    else
        Anim_SetFrameDurationScale(
            &((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile, *scale);
    if (NavMesh_ConsumeProbeEvent(group->route)) {
        if (SceneActorBehavior_RequestDescriptorTurn(actor, group->route, 0x20, 0x20, speed)) {
            SceneActorTerrain_EnterState(actor, 0, 0, 16);
        }
    } else if (SceneActorBehavior_AccelerateTowardDescriptor(actor, group->route, 0x20, 0x20,
                                                             speed)) {
        SceneActorChase_SetState(actor, 3, 0, 0);
        Ghoul_SetDiscFlags(control, GHOUL_DISC_RETREAT_READY);
        return;
    }
    actor->base.counter2AC++;
}

// confidence=low: restarts saved control or advances behavior after callbacks complete.

void SceneActorControl_RestartOrAdvance(struct ChaseActor *actor)
{
    struct Ghoul *control = actor->base.context;
    if (SceneActorControl_TakeFlag(&actor->base.field2B1)) {
        SceneActorChase_SetControl(actor, actor->base.onEntry, 2);
    }
    if (!control->discCooldown) {
        if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque)) {
            Ghoul_ClearPendingRoute(&control->discFlags);
            return;
        }
        if (SceneActorReaction_BeginContactResponse(actor)) {
            Ghoul_ClearPendingRoute(&control->discFlags);
            return;
        }
    }
    if (actor->base.stepDone)
        SceneActorTerrain_EnterState(actor, 0, 0, 15);
    else
        ++actor->base.counter2AC;
}

void Ghoul_WaitForRouteResult(struct ChaseActor *actor)
{
    u8 busy;
    if (SceneActorControl_TakeFlag(&actor->base.field2B1)) {
        SceneActorChase_SetControl(actor, actor->base.onEntry, 2);
    }
    busy = Callback_InvokeActor(actor, actor->base.contactQuery.opaque);
    if (!busy) {
        if (!SceneActorReaction_BeginContactResponse(actor)) {
            if (actor->base.stepDone) {
                SceneActorChase_SetState(actor, 0, 0, 5);
                SceneActorChase_SetControl(actor, actor->base.onStanding, 0);
            } else
                actor->base.counter2AC++;
        }
    }
}

void SceneActorRoute_UpdateWaitPhase(struct ChaseActor *);
void SceneActorRoute_UpdateTriggeredWaitPhase(struct ChaseActor *);
void SceneActorRoute_UpdateAdvancePhase(struct ChaseActor *);
void SceneActorRoute_UpdateTimedPhase(struct ChaseActor *);
void SceneActorRoute_UpdateContactRecovery(struct ChaseActor *);
void SceneActorRoute_UpdateReturnEntry(struct ChaseActor *);
void SceneActorRoute_UpdateRouteCompletion(struct ChaseActor *);
void SceneActorControl_UpdateRouteApproach(struct ChaseActor *);
void SceneActorReaction_UpdateRouteRecovery(struct ChaseActor *);
void SceneActorRoute_UpdateDelayedEntry(struct ChaseActor *);
void SceneActorControl_UpdateContactWait(struct ChaseActor *);
void SceneActorReaction_UpdateContactRoute(struct ChaseActor *);
void SceneActorControl_UpdateEntryTransition(struct ChaseActor *);
void SceneActorReaction_UpdateRouteReturn(struct ChaseActor *);
static void *sGhoulActionHandlers[] = {
    SceneActorRoute_UpdateWaitPhase,
    SceneActorRoute_UpdateTriggeredWaitPhase,
    SceneActorRoute_UpdateAdvancePhase,
    SceneActorRoute_UpdateTimedPhase,
    NULL,
    SceneActorRoute_UpdateContactRecovery,
    SceneActorRoute_UpdateReturnEntry,
    SceneActorRoute_UpdateRouteCompletion,
    SceneActorControl_UpdateRouteApproach,
    SceneActorReaction_UpdateRouteRecovery,
    SceneActorRoute_UpdateDelayedEntry,
    SceneActorControl_UpdateContactWait,
    SceneActorReaction_UpdateContactRoute,
    SceneActorControl_UpdateEntryTransition,
    SceneActorReaction_UpdateRouteReturn,
    Ghoul_UpdateProbeApproach,
    SceneActorControl_RestartOrAdvance,
    Ghoul_WaitForRouteResult,
};

void Ghoul_SetActionHandlers(struct ChaseActor *actor)
{
    actor->base.callbacks284 = sGhoulActionHandlers;
}

void Ghoul_UpdateAimedDiscThrow(struct ChaseActor *);

static inline void Ghoul_SetMotionFlags(struct ChaseActor *actor, u16 bits)
{
    SceneActorChase_SetFlagComponent((struct SceneActorChaseFlags16 *)&actor->base.motionFlags,
                                     bits);
}

/* Start a disc attack, then restore pursuit after its configured recovery delay. */

void Ghoul_UpdateAimedDiscControl(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    struct Ghoul *context = actor->base.context;
    if (SceneActorControl_TakeStateEntry(actor)) {
        Ghoul_SetMotionFlags(actor, 0x100);
        SceneActorChase_SetControl(actor, Ghoul_UpdateAimedDiscThrow, 0x23);
        context->discCooldown = context->throwCount;
    }
    if (actor->base.stepDone) {
        SceneActorChase_ClearMotionFlagComponent(actor, 0x100);
        SceneActorChase_ClearWordFlags(&actor->base.statusFlags, 4);
        SceneActorAnimation_SelectDirectionalEntry((void *)actor, 0);
        SceneActorDelay_Prepare((void *)&group->saved, group->common.gate.control, 12,
                                context->recoveryDelay);
        SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAfterDelay, 14);
        SceneActorChase_SetState(actor, 3, 0, 0);
        if (!SceneActorChase_TryRoute(actor, group->route, &actor->base.body.position,
                                      &context->discTargets[0]))
            Callback_InvokeActor(actor, group->fallback);
    } else {
        actor->base.counter2AC++;
    }
}

static void *sGhoulBehaviorHandlers[] = {
    Ghoul_UpdateAimedDiscControl,
};

void Ghoul_SetSpecialHandlers(struct ChaseActor *actor)
{
    actor->base.behaviorCallbacks = sGhoulBehaviorHandlers;
}

void Ghoul_EnterIdleControl(struct ChaseActor *actor)
{
    SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
    SceneActorChase_SetState(actor, 0, 2, 0);
}

/* Refresh the chase gate from the actor's tracking flags. */

void Ghoul_RefreshMotionRoute(struct ChaseActor *actor)
{
    if (SceneActorChase_TrackingFlags(&actor->base.tracking, 8)) {
        {
            u16 *flags = &actor->group.common.gate.flags;
            u32 mask = 4;
            mask |= *flags;
            *flags = mask;
        }
        {
            u32 mask = 128;
            mask |= actor->base.motionFlags;
            actor->base.motionFlags = mask;
        }
        actor->group.common.gate.counter = actor->group.common.gate.duration;
        if (SceneActorTurn_Flags(&actor->base.motionFlags, 0x100))
            return;
        Ghoul_EnterIdleControl(actor);
    } else {
        SceneActorChase_SetPhase(actor, 1, 0);
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
    }
    {
        struct SceneActorReactionMotion *motion = (void *)&actor->base.tracking.target;
        u32 mask = 8;
        mask |= motion->flags;
        motion->flags = mask;
    }
}

// confidence=low: sets actor timed route-return command and validates the current contact target.

static inline void Ghoul_PrepareReturnAction(struct SceneActorDelayedResponse *input, u32 time,
                                             void *callback, u32 kind)
{
    struct SceneActorDelayedResponse *action = input;
    void *target = callback;
    u32 behavior = kind;
    u32 duration = time;
    action->delay = duration;
    action->control = target;
    action->state = 0;
    action->phase = 0;
    action->behavior = behavior;
}

static inline void Ghoul_PrepareSavedReturnAction(struct ChaseActor *actor, u32 time, u32 kind)
{
    struct SceneActorDelayedResponse *action = (void *)&actor->group.saved;
    void *target;
    u32 behavior;
    u32 duration;
    target = actor->base.onAlternateEntry;
    behavior = kind;
    duration = time;
    action->delay = duration;
    action->control = target;
    action->state = 0;
    action->phase = 0;
    action->behavior = behavior;
}

void Ghoul_ResumeContactRoute(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group;

    u16 blocked = SceneActorChase_QueryMotionFlags(actor, 0x100);
    if (blocked)
        return;
    group = &actor->group;
    SceneActorChase_SetState(actor, 3, 1, 0);
    SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAfterDelay, 14);

    if (SceneActorChase_QueryMotionFlags(actor, 0x80)) {
        actor->base.field2C2 = 32;
        Ghoul_PrepareReturnAction((void *)&group->saved, 30, group->common.gate.control, 12);
        SceneActorChase_GroupSetFlags(group, 4);
        if (SceneActorChase_QueryMotionFlags(actor, 0x80)) {
            group->common.gate.counter += 300;
            if (group->common.gate.counter > group->common.gate.duration)
                group->common.gate.counter = group->common.gate.duration;
        }
    } else {
        SceneActorChase_SetActorFlags(actor, 16);
        actor->base.field2C2 = 32;
        Ghoul_PrepareSavedReturnAction(actor, 60, 7);
    }
    SceneActorChase_SnapToRoute(group->destination, &group->homeRoute);
    group->destination->pad = 0;
    if (!SceneActorChase_TryRoute(actor, group->route, &actor->base.body.position,
                                  &(actor->base.tracking.target)->position)) {
        Callback_InvokeActor(actor, group->fallback);
    }
    return;
}

void SceneActorCollision_InitBody(void *, struct ContactPackedVector *,
                                  struct ContactPackedVector *, void *, void *);

void SceneActorCollision_InitAttack(void *, struct ContactPackedVector *,
                                    struct ContactPackedVector *, void *, u32, void *);

void Ghoul_InitCollision(struct ChaseActor *actor)
{
    struct ContactPackedVector bounds, offset;
    bounds.x = 0x40;
    bounds.y = 0x80;
    bounds.z = 0x40;
    *(u32 *)&offset = 0x800000;
    ((u32 *)&offset)[1] &= 0xFFFF0000;
    SceneActorCollision_InitBody(actor, &bounds, &offset, Ghoul_OnBodyCollision, actor);
    bounds.x = 0x40;
    bounds.y = 0x64;
    bounds.z = 0x40;
    offset.x = 0;
    offset.y = 0x80;
    offset.z = 0;
    SceneActorCollision_InitAttack(actor, &bounds, &offset, Ghoul_OnAttackCollision, 0, actor);
}

/* The command stepper uses the exact shared route-reset implementation. */

void SceneActorMovement_ResolveRoutePosition(void *);

// confidence=low: resets the ghoul route timers, positions, and response state before stepping animation.

void SceneActorReaction_ResetResponseState(void *, const void *, u32);

void Ghoul_ResetRouteState(struct ChaseActor *actor)
{
    struct Ghoul *context = actor->base.context;
    context->unknown62A = 0;
    context->discFlags = 0;
    context->discCooldown = 0;
    context->routeDelay = 0;
    Memory_Clear(actor->group.destination, 8);
    Memory_Clear(&context->discTargets[1], 8);
    Memory_Clear(&context->discTargets[0], 8);
    SceneActorReaction_ResetResponseState(&actor->group.saved, sSourceFileBokucomC, 0x92);
    SceneActorMovement_ResolveRoutePosition(actor);
    SceneActorAnimation_SelectDirectionalEntry((void *)actor, 0);
    {
        struct SceneActorControlMotionDrawable *drawable = actor->base.drawable;
        DisplaySequence_StepState(drawable, &drawable->sequence);
    }
}

void Ghoul_OnLifecycleEvent(void)
{
}

void Ghoul_BindProfile(struct ChaseActor *actor)
{
    actor->base.profileId = SceneActorProfiles_FindOrAdd(4, 0);
}

static u16 sGhoulAnimationCodes[] = {0x150, 0x150, 0x0, 0xB4};

u32 Bat_LookupAnimationEntry(void *object)
{
    struct ChaseActor *actor = object;
    struct DisplaySequenceState *sequence =
        &((struct SceneActorControlMotionDrawable *)actor->base.drawable)->sequence;
    struct DisplaySequenceState *currentSequence = sequence;

    if (sequence->elapsed == 0) {
        MonsterInit_SetStatusFlags(actor, 0x10000);
        if (sequence->index <= 3)
            return sGhoulAnimationCodes[sequence->index];
        if ((u16)(sequence->index - 10) <= 3)
            return sGhoulAnimationCodes[currentSequence->index - 10];
    }
    return 0;
}

void Ghoul_TickCooldown(struct ChaseActor *actor)
{
    struct Ghoul *context = actor->base.context;
    if (context->discCooldown != 0)
        context->discCooldown--;
}

/* Ghoul_SelectRandomRoutePoint: Chooses a random entry different from the current index and resets its progress byte */

s32 Mod(s32, s32);

u8 *Path_GetPointData(u8 *);

static inline u32 Ghoul_RouteRandomSample(void)
{
    u32 offset;
    gRandomIndex = (gRandomIndex + 1) & 1023;
    offset = gRandomIndex * 2;
    return *(u16 *)(offset + (u32)RANDOM_TABLE_ADDR);
}

void Ghoul_SelectRandomRoutePoint(struct ChaseActor *actor)
{
    struct SceneActorRouteCursor *route = (void *)&actor->group.homeRoute;
    struct SceneActorRouteCursor *selectedRoute = route;
    u8 pointIndex;
    pointIndex = Mod(Ghoul_RouteRandomSample(), route->definition->pointCount);
    if (pointIndex == route->pointIndex)
        pointIndex = Mod(pointIndex + 1, route->definition->pointCount);
    selectedRoute->pointIndex = pointIndex;
    selectedRoute->unknown3 = 0;
    selectedRoute->point = (void *)Path_GetPointData((void *)selectedRoute->definition) +
                           selectedRoute->pointIndex * 8;
}

s32 Math_Atan2(s32, s32);

static inline void Ghoul_SelectRandomPoint(u8 *cursor)
{
    struct SceneActorChaseRouteSelection *p = (struct SceneActorChaseRouteSelection *)cursor;
    struct SceneActorChaseRouteSelection *q = p;
    u8 n;
    n = Mod(Ghoul_RouteRandomSample(), p->points->count);
    if (n == p->index)
        n = Mod(n + 1, p->points->count);
    q->index = n;
    q->phase = 0;
    q->current = (u16 *)(Path_GetPointData((void *)q->points) + q->index * 8);
}

static inline s32 Ghoul_DotXZ(struct ContactPosition *a, struct ContactPosition *b)
{
    return a->x * b->x + a->z * b->z;
}

static inline u32 Ghoul_RouteHeightAt(s32 cell, struct ContactPosition *position)
{
    struct SceneActorChaseTerrainCell *data = SceneActorChase_CellProperties(cell);
    u32 kind, height;
    kind = data->attributes >> 4;
    height = (data->attributes & 15) << 8;
    if (kind == 1)
        goto slopeZ;
    if (kind == 2)
        goto slopeX;
    goto done;
slopeZ:
    height -= *(u8 *)&position->z;
    goto done;
slopeX:
    height -= *(u8 *)&position->x;
done:
    return height;
}

static inline s32 Ghoul_RouteCellAt(struct ContactPosition *position)
{
    s32 x = position->x >> 8;
    x = Chase_CellIndex(x, position->z >> 8);
    return x;
}

static inline u32 Ghoul_RouteHeight(struct ContactPosition *position)
{
    return Ghoul_RouteHeightAt(Ghoul_RouteCellAt(position), position);
}

static inline void Ghoul_SnapToRoutePoint(struct ContactPosition *p,
                                          struct SceneActorChaseRouteSelection *route)
{
    p->x = ((u16 *)route->current)[0];
    p->z = ((u16 *)route->current)[1];
    p->y = Ghoul_RouteHeight(p);
}

void Ghoul_SelectRetreatRoutePoint(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    struct SceneActorChaseRouteSelection *route = (void *)&actor->group.homeRoute;
    u8 selected = 0;
    struct ContactPosition heading;
    struct ContactPosition offset;
    u8 angle;
    u16 *entry;
    s32 pointIndex;
    u8 found;
    u8 *cursor;
    angle = Math_Atan2(actor->base.tracking.target->position.x - actor->base.body.position.x,
                       actor->base.tracking.target->position.z - actor->base.body.position.z);
    heading.x = (gSineTable[(angle + 64) & 255] * 10) >> 12;
    heading.z = (gSineTable[angle] * 10) >> 12;
    entry = (u16 *)Path_GetPointData((void *)route->points);
    found = 0;
    for (pointIndex = 0; pointIndex < (route->points->count); pointIndex++) {
        offset.x = entry[0] - actor->base.body.position.x;
        offset.z = entry[1] - actor->base.body.position.z;
        if (Ghoul_DotXZ(&heading, &offset) < 0) {
            u32 coordinates = *((u32 *)entry);
            if (coordinates ==
                (*(u32 *)((struct SceneActorChaseRouteSelection *)&group->homeRoute)->current))
                continue;
            selected = pointIndex;
            found = 1;
            break;
        }
        entry += 4;
    }

    if (!found) {
        cursor = (u8 *)&group->homeRoute;
        Ghoul_SelectRandomPoint(cursor);
    } else {
        route->index = selected;
        route->phase = 0;
        route->current = entry;
        cursor = (u8 *)&group->homeRoute;
    }
    Ghoul_SnapToRoutePoint(group->destination, (void *)cursor);
    if (!SceneActorChase_TryRoute(actor, group->route, &actor->base.body.position,
                                  group->destination)) {
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0);
        SceneActorChase_SetState(actor, 3, 0, 0);
    } else {
        group->destination->pad = 1;
    }
}

// confidence=low: copies the owner context's 0x64A timer into 0x648, marks the context flags

// (set bit 0, clear bit 1), enters behavior 15 and starts the group's other route.

void SceneBody_StartRoute(void *, void *, u32, u32, u32);

static inline void Ghoul_StartAlternateRoute(void *body, void *path,
                                             struct SceneActorChaseGroup *group)
{
    u32 index = group->homeRoute.activeBranch ^ 1;
    u8 *routes = group->homeRoute.branches;
    SceneBody_StartRoute(body, path, routes[index], 0, 0);
}

void Ghoul_BeginAlternateRoute(struct ChaseActor *actor)
{
    struct Ghoul *context = actor->base.context;
    context->routeDelay = context->recoveryDelay;
    Ghoul_SetDiscFlags(context, 1);
    Ghoul_ClearDiscFlags(context, 2);
    MonsterInit_SetStatusFlags(actor, 4);
    SceneActorTerrain_EnterState(actor, 0, 0, 15);
    Ghoul_StartAlternateRoute(&actor->base.body, &actor->group.homeRoute, &actor->group);
    Ghoul_SelectRetreatRoutePoint(actor);
    Ghoul_ClearDiscFlags(context, 2);
}

/* Keyword 'x' supplies a script and its frame delay. */

void Ghoul_ReadDelayedScript(struct ChaseActor *actor)
{
    struct Ghoul *context = (struct Ghoul *)actor->base.context;

    if (Script_SeekToKeyword(0x78) != 0) {
        s32 script, delay;

        if (Script_GetPc() != 0)
            script = Script_GetValue();
        else
            script = 0;
        context->delayedScript = script;

        if (Script_GetPc() != 0)
            delay = Script_GetValue();
        else
            delay = 0;
        context->scriptDelay = delay;
        context->scriptElapsed = 0;
    } else {
        context->delayedScript = 0;
        context->scriptDelay = 0;
        context->scriptElapsed = 0;
    }
}

void Bat_TickDelayedScript(struct ChaseActor *actor)
{
    struct Ghoul *context = actor->base.context;
    if (context->delayedScript) {
        context->scriptElapsed++;
        if (context->scriptElapsed >= context->scriptDelay) {
            Script_Call(context->delayedScript, NULL);
            context->delayedScript = 0;
            context->scriptDelay = 0;
            context->scriptElapsed = 0;
        }
    }
}

/* Resolve contact flags, the hurt animation, and pursuit recovery. */

u8 Ghoul_ReactToContact(struct ChaseActor *actor)
{
    struct Ghoul *context = actor->base.context;
    struct SceneActorChaseGroup *group = &actor->group;
    if (!(actor->base.hitAttributes & 0x20000)) {
        if (actor->base.reactionSoundVariant == 0)
            Sound_PlaySong(0x211);
        else
            Sound_PlaySong(0xD4);
    }
    Bat_TickDelayedScript(actor);
    if (SceneActorChase_QueryMotionFlags(actor, 0x2000)) {
        actor->base.body.direction = actor->base.reactionDirection + 0x80;
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, 0);
        SceneActorChase_ClearMotionFlags(actor, 0x2020);
        SceneActorChase_SetActorFlags(actor, 0x10);
        group->destination->pad = 0;
        SceneActorChase_TrackPlayer(actor);
        if (!SceneActorChase_Arrive(actor)) {
            if (!SceneActorChase_TryRoute(actor, group->route, &actor->base.body.position,
                                          &actor->base.tracking.target->position)) {
                Callback_InvokeActor(actor, group->fallback);
                return 0;
            }
        }
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        SceneActorChase_SetBehavior(actor, 7);
        actor->base.field2C2 = 32;
        return 1;
    }
    if (SceneActorChase_QueryMotionFlags(actor, 0x8002)) {
        SceneActorChase_ClearMotionFlags(actor, 0x20);
        return 0;
    }
    if (actor->base.hitReactionFlags & 0xC0000) {
        SceneActorChase_SetControl(actor, actor->base.onReaction, 0x12);
        SceneActorChase_SetState(actor, 3, 0, 0);
        SceneActorChase_ClearWordFlags(&actor->base.statusFlags, 0x1000000);
        return 1;
    }
    SceneActorChase_ClearMotionFlags(actor, 0x20);
    if (SceneActorChase_QueryMotionFlags(actor, 0x100))
        return 0;
    if (actor->base.hitLockTimer)
        return 0;
    SceneActorChase_ClearBits(&context->discFlags, 1);
    if (SceneActorChase_QueryMotionFlags(actor, 0x80)) {
        SceneActorChase_BeginContactAnimation(actor);
        if (!actor->base.tracking.target)
            return 0;
        SceneActorChase_TrackPlayer(actor);
        SceneActorChase_SetActorFlags(actor, 0x80);
        SceneActorChase_GroupSetFlags(group, 4);
        if (!SceneActorChase_Arrive(actor)) {
            if (!SceneActorChase_TryRoute(actor, group->route, &actor->base.body.position,
                                          &actor->base.tracking.target->position)) {
                Callback_InvokeActor(actor, group->fallback);
                return 0;
            }
        }
        SceneActorChase_SetControl(actor, group->common.gate.control, 0x1A);
        SceneActorChase_SetBehavior(actor, 12);
        return 1;
    }
    SceneActorChase_BeginContactAnimation(actor);
    if (!actor->base.tracking.target)
        return 0;
    SceneActorChase_TrackPlayer(actor);
    SceneActorChase_SetActorFlags(actor, 0x10);
    group->destination->pad = 0;
    if (!SceneActorChase_Arrive(actor)) {
        if (!SceneActorChase_TryRoute(actor, group->route, &actor->base.body.position,
                                      &actor->base.tracking.target->position)) {
            Callback_InvokeActor(actor, group->fallback);
            return 0;
        }
    }
    SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
    SceneActorChase_SetBehavior(actor, 7);
    actor->base.field2C2 = Div(64, 3);
    return 1;
}

/* Tentative: the context pending flag requests a delayed restart from the route origin. */

void SceneActor_FacePositionXZ(void *, s32, s32);

static inline u8 Ghoul_TestPendingRoute(struct Ghoul *context, u32 mask, u16 **pending)
{
    u16 *pointer = &context->discFlags;
    u32 value = *pointer & mask;
    *pending = pointer;
    if (value)
        return 1;
    return 0;
}

s32 Ghoul_ResumePendingRoute(struct ChaseActor *actor)
{
    struct Ghoul *context = actor->base.context;
    struct SceneActorChaseGroup *group = &actor->group;
    struct ChaseRouteProbe **routeSlot;
    u16 *pending;
    struct ChaseRouteProbe *route;
    void *body;
    if (SceneActor_ActionsBlocked(actor))
        return 1;
    if (!Ghoul_TestPendingRoute(context, 1, &pending))
        return 1;
    if (SceneActorChase_QueryMotionFlags(actor, 0xA107))
        return 1;
    if (context->routeDelay)
        context->routeDelay--;
    else {
        u32 *p = &actor->base.statusFlags;
        u32 mask = ~4;
        *p = mask & (*p);
        body = &actor->base.body.id;
        routeSlot = &group->route;
        route = *routeSlot;
        SceneActor_FacePositionXZ(body, route->destination.x, route->destination.z);
        SceneActorAnimation_SelectDirectionalEntry((void *)actor, 0);
        SceneActorDelay_Prepare((void *)&group->saved, group->common.gate.control, 12, 30);
        SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAfterDelay, 14);
        SceneActorChase_SetState(actor, 3, 1, 0);
        SceneBody_StartRoute(body, &group->homeRoute, group->homeRoute.routeId,
                             group->homeRoute.parameterB, group->homeRoute.pointId);
        {
            void *route = *routeSlot;
            struct ContactPosition *position = &actor->base.body.position;
            SceneActorChase_TryRoute(actor, route, position, Ghoul_InitialDiscTarget(context));
        }
        {
            u32 mask = ~1;
            *pending = mask & (*pending);
        }
    }
    return 1;
}

u32 Ghoul_UpdateCooldown(struct ChaseActor *actor)
{
    Ghoul_TickCooldown(actor);
    return 1;
}

void Ghoul_UpdateSpecialActionControl(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeStateEntry(actor))
        SceneActorChase_SetControl(actor, Ghoul_UpdateDiscThrow, 35);
    if (actor->base.stepDone) {
        Trigger_ConsumePending(actor->base.receiver, 1);
        SceneActorChase_SetControl(actor, actor->base.onStanding, 0);
        SceneActorChase_SetState(actor, 2, 0, 2);
    } else {
        ++actor->base.counter2AC;
    }
}

void Ghoul_UpdateAnimationElevenControl(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeStateEntry(actor))
        SceneActorChase_SetControl(actor, SceneActorReaction_PlayAnimationBUntilComplete, 10);
    if (actor->base.stepDone) {
        Trigger_ConsumePending(actor->base.receiver, 1);
        SceneActorChase_SetControl(actor, actor->base.onStanding, 0);
        SceneActorChase_SetState(actor, 2, 0, 2);
    } else {
        ++actor->base.counter2AC;
    }
}

void Ghoul_UpdateAttackControl(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeStateEntry(actor))
        SceneActorChase_SetControl(actor, Ghoul_UpdateDisplacementRecovery, 18);
    if (actor->base.stepDone) {
        Trigger_ConsumePending(actor->base.receiver, 1);
        SceneActorChase_SetControl(actor, actor->base.onStanding, 0);
        SceneActorChase_SetState(actor, 2, 0, 2);
    } else {
        ++actor->base.counter2AC;
    }
}

void SceneActorControl_AdvancePhase(struct ChaseActor *);
void SceneActorControl_BeginIdleControl(struct ChaseActor *);
void SceneActorControl_UpdateSavedControlPhase(struct ChaseActor *);
void SceneActorControl_UpdateTriggerApproach(struct ChaseActor *);
void SceneActorControl_UpdateTriggerPhase(struct ChaseActor *);
void SceneActorControl_UpdateCallbackTrigger(struct ChaseActor *);
static void *sGhoulReactionHandlers[] = {
    SceneActorControl_AdvancePhase,
    SceneActorControl_BeginIdleControl,
    SceneActorControl_UpdateSavedControlPhase,
    SceneActorControl_UpdateTriggerApproach,
    SceneActorControl_UpdateTriggerPhase,
    SceneActorControl_UpdateCallbackTrigger,
    Ghoul_UpdateSpecialActionControl,
    Ghoul_UpdateAnimationElevenControl,
    Ghoul_UpdateAttackControl,
};

void Ghoul_SetBehaviorTable(struct ChaseActor *actor)
{
    actor->base.callbacks29C = sGhoulReactionHandlers;
}

void SceneActorControl_DispatchControl(void *);

s32 Ghoul_Update(struct ChaseActor *actor)
{
    Ghoul_ResumePendingRoute(actor);
    if (SceneActorChase_QueryMotionFlags(actor, 0x2000) || actor->base.hitLockTimer == 0) {
        Callback_InvokeActor(actor, actor->base.stateCallbacks[actor->base.state2A8]);
        SceneActorControl_DispatchControl(actor);
    }
    Ghoul_UpdateCooldown(actor);
    return 1;
}

void SceneActor_UpdateBehaviorCallbacks(void *);

u32 Ghoul_OnMessage(struct ChaseActor *actor)
{
    SceneActor_UpdateBehaviorCallbacks(actor);
    return 0;
}

void SceneActorEffects_ReleaseResources(void *);

u32 Ghoul_Destroy(struct ChaseActor *actor)
{
    SceneActorEffects_ReleaseResources(actor);
    return 0;
}

void Bat_UpdateRecoilRecovery(void);

void Bat_UpdateDefeat(void);

void SceneActorReaction_OnEnemyDefault(void);

u8 SceneActorTarget_UpdateTrackedContact(void *);

void SceneActorTarget_ResolvePendingObject(void);

void SceneActorReaction_ResolvePlacementDamage(void);

void SceneActorPlacement_ResetStateThree(void);

void Bat_ResumeSavedTarget(void);

void SceneActorReaction_BeginTargetRecovery(void);

void Bat_UpdateAnimationRequest(void);

void SceneActorScript_OnCommand(void *actor, const u16 *command);

void SceneActorBehavior_InitializeShadow(void *);

void SceneActorPlacement_HideActor(void *, s32);

void SceneActorBehavior_InstallCallbackTables(void *);

void SceneActorTerrain_ReadScriptParameters(void *);

void SceneActorRegistry_SetObjectContext(void *, void *, s32, s32);

void AnimData_SelectPaletteBank(void *, s32);

u8 SceneActorRegistry_LinkActor(void *);

static inline void GhoulInit_InstallRouteDefaults(struct ChaseActor *rootActor)
{
    rootActor->base.routeReset = Ghoul_ResetRouteState;
    rootActor->base.reactionGate = Ghoul_RefreshMotionRoute;
}

static inline void GhoulInit_InstallCompletionCallbacks(struct ChaseActor *rootActor)
{
    rootActor->base.onMessage = SceneActorScript_OnCommand;
    rootActor->base.update = (SceneActorResultCallback)Ghoul_OnMessage;
    rootActor->base.destroy = (SceneActorResultCallback)Ghoul_Destroy;
}

static inline void GhoulInit_InitializePaletteRange(struct ChaseActor *actor, u32 alternate,
                                                    u32 current)
{
    actor->base.alternatePalette = MonsterInit_GetPaletteBase(actor) + alternate;
    actor->base.paletteBank = MonsterInit_GetPaletteBase(actor) + current;
}

static inline struct ChaseActor *Ghoul_AllocateDrawable(struct ChaseActor *actor, u32 size)
{
    actor->base.drawable = Heap_Alloc(size);
    Memory_Clear(actor->base.drawable, size);
    return actor;
}

s32 Ghoul_Init(void *object)
{
    struct Ghoul *rootActor = object;
    struct ChaseActor *actor = object;
    struct SceneActorChaseGroup *group = &rootActor->chase.group;
    struct SceneActorBody *body = &rootActor->chase.base.body;
    struct ContactPosition origin;
    u32 flag;
    s32 mode;

    rootActor->discFlags = 0;
    SceneActorRegistry_SetObjectContext(actor, actor, 0, 1);
    MonsterInit_SetCategory(actor, MONSTER_CATEGORY_GHOUL);
    Ghoul_BindProfile(actor);
    Ghoul_ReadDelayedScript(actor);

    if (MonsterInit_GetDrawableKind(actor) == 0) {
        u8 *heap;
        heap = MonsterInit_Drawable(Ghoul_AllocateDrawable(actor, 0x5C));
        MonsterInit_InitializeSprite(heap, 0x9247, 0x1DF8);
        if (MonsterInit_GetCategory(actor) == 0x11 || MonsterInit_GetCategory(actor) == 0x17)
            heap[7] = 1;
        actor->base.body.direction = 0;
    } else {
        u8 *heap;
        heap = ((Ghoul_AllocateDrawable(actor, 0x80))->base.drawable);
        ZeroFill8(&origin);
        MonsterInit_InitializeWidget(heap, 0xCB05, 0x9247, &origin);
        actor->base.animationIndex = 0xFF;
    }
    MonsterInit_LoadPursuitBody(rootActor);
    if (Script_SeekToKeyword('P')) {
        rootActor->discKind = MonsterInit_ReadByte(0x78);
        rootActor->recoveryDelay = MonsterInit_ReadHalfword(0x78);
        rootActor->throwCount = MonsterInit_ReadHalfword(0x78);
    } else {
        rootActor->discKind = 0x78;
        rootActor->recoveryDelay = 0x78;
    }
    MonsterInit_ReadPalette(actor, 0x192, 0x192);
    GhoulInit_InitializePaletteRange(actor, 4, 0);
    Ghoul_InitCollision(actor);
    MonsterInit_InstallAnimationCallbacks(
        actor, Ghoul_Update, Bat_LookupAnimationEntry, Ghoul_TurnTowardRoute, Ghoul_UpdateIdleState,
        Ghoul_UpdateStandingState, Ghoul_UpdateHiddenRecovery, Bat_UpdateRecoilRecovery,
        Bat_UpdateDefeat, SceneActorReaction_OnEnemyDefault, SceneActorTarget_UpdateTrackedContact,
        SceneActorTarget_ResolvePendingObject, SceneActorReaction_ResolvePlacementDamage,
        SceneActorPlacement_ResetStateThree);
    MonsterInit_InitializeGroupWithBounds(group, &rootActor->routeBounds, &rootActor->routePosition,
                                          Ghoul_UpdateDyingState, Bat_ResumeSavedTarget,
                                          SceneActorReaction_BeginTargetRecovery,
                                          Bat_UpdateAnimationRequest, 1, body);
    SceneActorMovement_ResolveRoutePosition(rootActor);
    GhoulInit_InstallRouteDefaults(actor);
    MonsterInit_SetContactCallback(actor, Ghoul_ReactToContact);
    group->responseCallback = Ghoul_OnLifecycleEvent;
    group->routeRestoreCallback = Ghoul_ResumeContactRoute;
    MonsterInit_SetTargetingFlags(&actor->base.tracking, 1);
    MonsterInit_SetBehaviorFlags(actor, 0x1600000);
    MonsterInit_SetStatusFlags(actor, 0x8000000);
    SceneActorBehavior_InitializeShadow(actor);
    SceneActorTerrain_ReadScriptParameters(actor);
    MonsterInit_ReadInitialMode(actor);
    flag = 0;
    if (MonsterInit_TestMotionFlags(actor, 4)) {
        MonsterInit_SetStatusFlags(actor, 0x2000);
        flag = 1;
    }
    if (flag != 1) {
        MonsterInit_SetState(actor, 0, 0, 0);
        MonsterInit_SetControl(actor, MonsterInit_GetStandingControl(actor), 0);
    }
    MonsterInit_InitializeRegion(actor);
    if (MonsterInit_TestMotionFlags(actor, 0x40))
        MonsterInit_MaskColliderFlags(&actor->base.colliderA, ~0x100);
    if (Script_GetKeywordValue('S', 0) != 0 || !MonsterInit_IsInCurrentRegion(actor))
        SceneActorPlacement_HideActor(actor, 0);
    SceneActorAnimation_SelectDirectionalEntry((void *)actor, 0);
    if (MonsterInit_GetDrawableKind(actor) == 0)
        DisplaySequence_Step(actor->base.drawable);
    else
        Anim_Step(&((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile,
                  actor->base.drawable);
    MonsterInit_InitializeReceiver(actor);
    SceneActorBehavior_InstallCallbackTables(actor);
    Ghoul_SetActionHandlers(actor);
    Ghoul_SetBehaviorHandlers(actor);
    Ghoul_SetSpecialHandlers(actor);
    Ghoul_SetBehaviorTable(actor);
    MonsterInit_SaveControl(MonsterInit_SavedControlOf(actor), actor);
    GhoulInit_InstallCompletionCallbacks(actor);
    if (!SceneActorRegistry_LinkActor(actor))
        return -1;
    return 0;
}

void Ghoul_Create(void)
{
    struct Ghoul *ghoul = Heap_Alloc(sizeof(*ghoul));
    if (ghoul != 0) {
        Memory_Clear(ghoul, sizeof(*ghoul));
        if (Ghoul_Init(ghoul) < 0) {
            Ghoul_Destroy((void *)ghoul);
            Heap_Free(ghoul);
        }
    }
}
