#include "global.h"
#include "scene/actor/scene_actor_control_helpers.h"
#include "engine/engine.h"
#include "player/player.h"
#include "engine/ram.h"
#include "scene/motion/scene_actor_availability.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/actor/scene_actor_visibility.h"
#include "scene/actor/scene_actor_state.h"
#include "scene/actor/scene_actor_placement.h"
#include "scene/actor/scene_actor_status.h"
#include "engine/math/math_shift.h"

/* SceneActorControl_ReturnSuccess: Returns constant 1; provisional success stub with no known callers */

s32 SceneActorControl_ReturnSuccess(void)
{
    return 1;
}

extern s16 gSineTable[];

s32 Math_Atan2(s32, s32);

s32 Callback_InvokeActor(void *, void *);

/* The block at 0x3F0 of the control context; the position curve writes its position at 0x3FC. */
static inline u8 ApproachStoredPoint(struct ChaseActor *actor, struct SceneActorStoredCurve *curve,
                                     s32 inSpeed)
{
    struct SceneActorBody *motion = &actor->base.body;
    s32 speed = inSpeed;
    s16 dx = curve->position.x - motion->position.x;
    s16 dz = curve->position.z - motion->position.z;
    if (abs(dx) <= 32 && abs(dz) <= 32)
        return 1;
    if (dx || dz) {
        motion->direction = Math_Atan2(dx, dz);
        motion->motion.x +=
            Math_ShiftTowardZero(gSineTable[(motion->direction + 64) & 255] * speed, 12);
        motion->motion.z += Math_ShiftTowardZero(gSineTable[motion->direction] * speed, 12);
    }
    return 0;
}

static inline u8 MotionState_TestFlags(struct SceneActorControlMotionState *state, u32 mask)
{
    if (state->flags3D4 & mask)
        return 1;
    return 0;
}

static inline void MotionState_SetFlags(struct SceneActorControlMotionState *state, u32 mask)
{
    state->flags3D4 |= mask;
}

static inline void MotionState_ClearFlags(struct SceneActorControlMotionState *state, u32 mask)
{
    state->flags3D4 &= ~mask;
}

// confidence=low: homes on a stored point, then picks a new point around the player.

void SceneActorControl_WanderAroundPlayer(struct ChaseActor *actor)
{
    struct SceneActorControlMotionState *body = actor->base.context;
    if (SceneActorControl_TakeStateEntry(actor)) {
        struct SceneActorControlMotionState *context = actor->base.context;
        SceneActorTerrain_InstallControl(actor, actor->base.onAlternateEntry, 1);
        ZeroFill8(&context->vectors[2]);
        context->swayStep = 1;
    }
    SceneActorControl_TickSway(actor);
    if (ApproachStoredPoint(actor, &body->curve,
                            Callback_InvokeActor(actor, actor->base.animationQuery.opaque))) {
        if ((u8)SceneActorControl_AdvancePositionCurve(actor)) {
            struct ContactPosition target;
            u32 angle;
            gRandomIndex = (gRandomIndex + 1) & 0x3FF;
            angle = (u8)((u16 *)RANDOM_TABLE_ADDR)[gRandomIndex];
            target = *(struct ContactPosition *)&gPlayers[0]->position;
            target.x += Math_ShiftTowardZero(gSineTable[angle], 4);
            target.z += Math_ShiftTowardZero(gSineTable[(angle + 64) & 255], 4);
            SceneActorControl_StartPositionCurve(actor, &target);
            MotionState_ClearFlags(actor->base.context, 8);
        }
    } else {
        actor->base.stateTimer++;
    }
}

void SceneActorControl_UpdateTimedFacing(struct ChaseActor *);

void SceneActorControl_ResetCollisionPhase(struct ChaseActor *);

// confidence=low: waits a timed interval, homes on a stored point, then picks a new point.

void SceneActorControl_UpdateStoredMotion(struct ChaseActor *actor)
{
    struct SceneActorControlMotionState *body = actor->base.context;
    if (SceneActorControl_TakeStateEntry(actor)) {
        SceneActorTerrain_InstallControl(actor, SceneActorControl_UpdateTimedFacing, 0x24);
        ZeroFill8(&body->vectors[2]);
        body->swayStep = 1;
        body->waitTimer = 0;
        {
            u32 angle;
            struct ContactPosition target;
            gRandomIndex = (gRandomIndex + 1) & 0x3FF;
            angle = (u8)((u16 *)RANDOM_TABLE_ADDR)[gRandomIndex];
            target = *(struct ContactPosition *)&gPlayers[0]->position;
            target.x += Math_ShiftTowardZero(gSineTable[angle], 3);
            target.z += Math_ShiftTowardZero(gSineTable[(angle + 64) & 255], 3);
            SceneActorControl_InitPositionCurveEndpoints(actor, &target);
            SceneActorControl_AdvancePositionCurve(actor);
            MotionState_ClearFlags(body, 8);
        }
    }
    if (body->waitTimer != 0) {
        if (--body->waitTimer == 0) {
            SceneActorControl_StartPositionCurve(
                actor, (const struct ContactPosition *)&gPlayers[0]->position);
            MotionState_SetFlags(body, 8);
        }
    } else {
        SceneActorControl_TickSway(actor);
        if (ApproachStoredPoint(actor, &body->curve,
                                Callback_InvokeActor(actor, actor->base.animationQuery.opaque))) {
            if ((u8)SceneActorControl_AdvancePositionCurve(actor)) {
                struct ContactPosition target;
                u32 angle;
                gRandomIndex = (gRandomIndex + 1) & 0x3FF;
                angle = (u8)((u16 *)RANDOM_TABLE_ADDR)[gRandomIndex];
                target = *(struct ContactPosition *)&gPlayers[0]->position;
                target.x += Math_ShiftTowardZero(gSineTable[angle], 3);
                target.z += Math_ShiftTowardZero(gSineTable[(angle + 64) & 255], 3);
                SceneActorControl_InitPositionCurveEndpoints(actor, &target);
                SceneActorControl_AdvancePositionCurve(actor);
            }
        }
        if (actor->base.tracking.distance > 0xFDE8) {
            SceneActorControl_ResetCollisionPhase(actor);
            actor->base.body.direction = actor->base.tracking.heading;
            body->waitTimer = 0x1E;
            return;
        }
    }
    if (actor->base.stepDone) {
        SceneActorTerrain_EnterState(actor, 0, 0, 4);
    } else {
        actor->base.stateTimer++;
    }
}

static void *sSceneActorControlApproachBehaviors[] = {
    SceneActorControl_WanderAroundPlayer,
    SceneActorControl_UpdateStoredMotion,
};

void SceneActorControl_SetApproachCallbacks(struct RoomActor *actor)
{
    actor->behaviorCallbacks = sSceneActorControlApproachBehaviors;
}

static inline void SetDrawableAndShadow(struct ChaseActor *actor, u32 visible)
{
    if (visible) {
        ActorStatus_ClearDrawableFlags(actor, 1);
        ActorShadow_Enable(actor->base.shadow);
    } else {
        ActorStatus_SetDrawableFlags(actor, 1);
        ActorShadow_Disable(actor->base.shadow);
    }
}
void SceneActorControl_TickVisibility(struct ChaseActor *actor)
{
    struct SceneActorControlMotionState *state;
    if (SceneActor_ActionsBlocked((struct RoomActor *)actor))
        return;
    state = SceneActorControl_GetMotionState(actor);
    if (!MotionState_TestFlags(state, 0x60))
        return;
    if (state->visibilityFrame <= 19) {
        SetDrawableAndShadow(actor, (state->visibilityFrame >> 2) & 1);
    } else if (state->visibilityFrame <= 29) {
        SetDrawableAndShadow(actor, (state->visibilityFrame >> 1) & 1);
    } else if (MotionState_TestFlags(state, 0x20)) {
        ActorStatus_ClearDrawableFlags(actor, 1);
        MotionState_ClearFlags(state, 0x20);
        ActorShadow_Enable(actor->base.shadow);
    } else {
        ActorStatus_SetDrawableFlags(actor, 1);
        MotionState_ClearFlags(state, 0x40);
        ActorShadow_Disable(actor->base.shadow);
    }
    state->visibilityFrame++;
}

void SceneActorControl_StartStoredCurve(struct ChaseActor *actor)
{
    struct ContactPosition position;
    gRandomIndex = (gRandomIndex + 1) & 1023;
    position = actor->base.previousPosition;
    SceneActorControl_StartPositionCurve(actor, &position);
    SceneActorTerrain_EnterState(actor, 2, 0, 3);
    MotionState_ClearFlags(SceneActorControl_GetMotionState(actor), 8);
    actor->base.stateEntered = 0;
}

static inline u32 ReadFlags16(struct ChaseActor *actor, u32 inputMask)
{
    u32 mask = inputMask;
    u16 *flags;
    flags = &actor->base.motionFlags;
    return *flags & mask;
}

static inline u32 ReadFlags32(struct ChaseActor *actor, u32 inputMask)
{
    u32 mask = inputMask;
    u32 *flags;
    flags = &actor->base.statusFlags;
    return *flags & mask;
}

static inline u8 IsUnavailable(struct ChaseActor *input)
{
    struct ChaseActor *actor = input;
    if (actor) {
        if (ReadFlags16(actor, 0x40) || ReadFlags32(actor, 0x20000) || actor->base.health <= 0)
            return 1;
    }
    return 0;
}

/* actor must be nonnull: its control context is loaded before the availability gate. */

void SceneActorControl_RequestVisibility(struct ChaseActor *actor, const u16 *request)
{
    struct SceneActorControlMotionState *state = SceneActorControl_GetMotionState(actor);
    if (IsUnavailable(actor))
        return;
    if (!SceneActor_MaskedHalfword(0x4000, &actor->base.motionFlags))
        return;
    SceneActorPlacement_SetFlags(0x800, &actor->base);
    if (request[1] == 0) {
        if (!MotionState_TestFlags(state, 0x20)) {
            if (SceneActorVisibility_IsHidden(actor)) {
                state->visibilityFrame = 0;
                MotionState_ClearFlags(state, 0x50);
                MotionState_SetFlags(state, 0x20);
                Sound_PlaySong(0x21E);
            }
        }
    } else if (request[1] == 1) {
        if (!MotionState_TestFlags(state, 0x40)) {
            if (!SceneActorVisibility_IsHidden(actor)) {
                state->visibilityFrame = 0;
                MotionState_ClearFlags(state, 0x30);
                MotionState_SetFlags(state, 0x40);
                Sound_PlaySong(0x21E);
            }
        }
    } else {
        ActorStatus_SetDrawableFlags(actor, 1);
        ActorShadow_Disable(actor->base.shadow);
    }
}

u32 Trigger_ConsumePending(void *, u32);

// confidence=low: homes on a stored point, then consumes a pending trigger and restarts.

void SceneActorControl_UpdateWanderTarget(struct ChaseActor *actor)
{
    struct SceneActorControlMotionState *body = actor->base.context;
    if (SceneActorControl_TakeStateEntry(actor)) {
        struct SceneActorControlMotionState *context = actor->base.context;
        context->field3E0 = 0;
        context->swayStep = 1;
        SceneActorControl_StartStoredCurve(actor);
        SceneActorTerrain_InstallControl(actor, actor->base.onAlternateEntry, 1);
        ZeroFill8(&context->vectors[2]);
        SceneActorPlacement_SetFlags(0x800, &actor->base);
    }
    SceneActorControl_TickSway(actor);
    if (ApproachStoredPoint(actor, &body->curve,
                            Callback_InvokeActor(actor, actor->base.animationQuery.opaque))) {
        if ((u8)SceneActorControl_AdvancePositionCurve(actor)) {
            Trigger_ConsumePending(actor->base.receiver, 1);
            SceneActorTerrain_EnterState(actor, 2, 0, 2);
        }
    } else {
        actor->base.stateTimer++;
    }
}

void SceneActorControl_ConsumePendingEntry(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        SceneActorTerrain_InstallControl(actor, actor->base.onAlternateEntry, 1);
        Trigger_ConsumePending(actor->base.receiver, 1);
        SceneActorPlacement_SetFlags(0x800, &actor->base);
    }
    actor->base.stateTimer++;
}

void SceneActorControl_AdvancePhase(struct ChaseActor *);
static void *sSceneActorControlStoredMotionReactions[] = {
    SceneActorControl_AdvancePhase,
    NULL,
    SceneActorControl_ConsumePendingEntry,
    SceneActorControl_UpdateWanderTarget,
};

void SceneActorControl_SetStoredMotionCallbacks(struct RoomActor *actor)
{
    actor->scriptedCallbacks = sSceneActorControlStoredMotionReactions;
}

void SceneActorControl_TickHiddenResponse(u8 *);

void SceneActorControl_DispatchControl(u8 *);

u32 Bat_OnUpdate(struct RoomActor *p)
{
    SceneActorControl_TickHiddenResponse((void *)p);
    Callback_InvokeActor(p, p->stateCallbacks[p->state]);
    SceneActorControl_DispatchControl((void *)p);
    return 1;
}

void SceneActor_UpdateActiveCallbacks(u8 *);

u32 SceneActorControl_BindPrimaryPlayer(struct RoomActor *p)
{
    p->tracking.target = &((struct SceneActorChasePlayer *)gPlayers[0])->target;
    SceneActor_UpdateActiveCallbacks((void *)p);
    return 0;
}

void Sprite_Remove(void *);

void Anim_Remove(void *);

void Heap_Free(void *);

void SceneMessages_UnregisterReceiver(void *);

void Shadow_Destroy(void *);

void TerrainOverlay_QueueRemoveActor(void *);

void SceneBody_Unregister(void *);

void Collider_Remove(void *);

void SceneActorRegistry_UnlinkActor(void *);

u32 Bat_Destroy(struct RoomActor *s)
{
    u8 *p = s->drawable;
    u32 m;
    u32 v;
    if (s->drawableKind == 0)
        Sprite_Remove(p);
    else
        Anim_Remove(p + 0x20);
    Heap_Free(p);
    m = 0x100;
    if (SceneActorChase_TestField(&s->placementFlags, m))
        SceneMessages_UnregisterReceiver(s->receiver);
    if (s->shadow[0] == 1)
        Shadow_Destroy(s->shadow);
    m = 0x2000000;
    v = s->statusFlags & m;
    if (v == 0)
        TerrainOverlay_QueueRemoveActor(&s->body);

    SceneBody_Unregister(&s->body);
    Collider_Remove(&s->colliderA);
    SceneActorRegistry_UnlinkActor(s);
    return 0;
}
