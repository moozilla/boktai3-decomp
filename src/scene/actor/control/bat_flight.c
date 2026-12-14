#include "global.h"
#include "scene/actor/scene_actor_control_helpers.h"
#include "engine/engine.h"
#include "player/player.h"
#include "player/player_scene_body.h"
#include "engine/ram.h"
#include "scene/motion/scene_actor_availability.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/actor/scene_actor_visibility.h"
#include "scene/actor/scene_actor_state.h"
#include "scene/actor/scene_actor_placement.h"
#include "scene/actor/scene_actor_status.h"
#include "engine/math/math_shift.h"
#include "monsters/bat.h"

/* Bat_ReturnTrue: Returns constant 1; provisional success stub with no known callers */

s32 Bat_ReturnTrue(void)
{
    return 1;
}

extern s16 gSineTable[];

s32 Math_Atan2(s32, s32);

s32 Callback_InvokeActor(void *, void *);

/* Steers toward the curve's point at SPEED; true once within 32 units on both axes. */
static inline u8 Bat_SteerToward(struct ChaseActor *actor, struct SceneActorMotionSubject *curve,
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

static inline u8 Bat_TestFlags(struct Bat *bat, u32 mask)
{
    if (bat->flags & mask)
        return 1;
    return 0;
}

static inline void Bat_SetFlags(struct Bat *bat, u32 mask)
{
    bat->flags |= mask;
}

static inline void Bat_ClearFlags(struct Bat *bat, u32 mask)
{
    bat->flags &= ~mask;
}

/*
 * State (0,2,0): fly the curve to curve.position; at its end pick a new point at a random angle
 * 256 units from the player (sine >> 4) and curve there. Measured in scene 4148: every new
 * curve passes through (0,0,1) (Bat_StartCurve, Bat_TurnToHeading) for one frame.
 */

void Bat_CirclePlayer(struct ChaseActor *actor)
{
    struct Bat *bat = actor->base.context;
    if (SceneActorControl_TakeStateEntry(actor)) {
        /* the same bat; the ROM reads RoomActor.context again here */
        struct Bat *entering = actor->base.context;
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        ZeroFill8(&entering->clearedPosition);
        entering->swayStep = 1;
    }
    Bat_TickSway(actor);
    if (Bat_SteerToward(actor, &bat->curve,
                        Callback_InvokeActor(actor, actor->base.animationQuery.opaque))) {
        if ((u8)Bat_AdvanceCurve(actor)) {
            struct ContactPosition target;
            u32 angle;
            gRandomIndex = (gRandomIndex + 1) & 0x3FF;
            angle = (u8)((u16 *)RANDOM_TABLE_ADDR)[gRandomIndex];
            target = *(struct ContactPosition *)&gPlayers[0]->position;
            target.x += Math_ShiftTowardZero(gSineTable[angle], 4);
            target.z += Math_ShiftTowardZero(gSineTable[(angle + 64) & 255], 4);
            Bat_StartCurve(actor, &target);
            Bat_ClearFlags(actor->base.context, BAT_FLAG_DIVING);
        }
    } else {
        actor->base.stateTimer++;
    }
}

void Bat_UpdateRetreatAnimation(struct ChaseActor *);

void Bat_ResumeFlight(struct ChaseActor *);

/*
 * State (0,2,1), entered from Bat_OnAttackHit when a bite lands while the bat is pursuing: back
 * off along curves to points 512 units from the player (sine >> 3). Once the squared distance
 * passes 0xFDE8 (about 255 units) hover for 30 frames (waitTimer), then dive straight at the
 * player (BAT_FLAG_DIVING) and go back to circling. Measured in scene 4148: 29 of 29 retreats
 * ended in the dive; the other exit, Bat_UpdateRetreatAnimation's stepDone -> (0,0,4), never
 * happened.
 */

void Bat_UpdateRetreat(struct ChaseActor *actor)
{
    struct Bat *bat = actor->base.context;
    if (SceneActorControl_TakeStateEntry(actor)) {
        SceneActorChase_SetControl(actor, Bat_UpdateRetreatAnimation, 0x24);
        ZeroFill8(&bat->clearedPosition);
        bat->swayStep = 1;
        bat->waitTimer = 0;
        {
            u32 angle;
            struct ContactPosition target;
            gRandomIndex = (gRandomIndex + 1) & 0x3FF;
            angle = (u8)((u16 *)RANDOM_TABLE_ADDR)[gRandomIndex];
            target = *(struct ContactPosition *)&gPlayers[0]->position;
            target.x += Math_ShiftTowardZero(gSineTable[angle], 3);
            target.z += Math_ShiftTowardZero(gSineTable[(angle + 64) & 255], 3);
            Bat_SetCurveEndpoints(actor, &target);
            Bat_AdvanceCurve(actor);
            Bat_ClearFlags(bat, BAT_FLAG_DIVING);
        }
    }
    if (bat->waitTimer != 0) {
        if (--bat->waitTimer == 0) {
            Bat_StartCurve(actor, (const struct ContactPosition *)&gPlayers[0]->position);
            Bat_SetFlags(bat, BAT_FLAG_DIVING);
        }
    } else {
        Bat_TickSway(actor);
        if (Bat_SteerToward(actor, &bat->curve,
                            Callback_InvokeActor(actor, actor->base.animationQuery.opaque))) {
            if ((u8)Bat_AdvanceCurve(actor)) {
                struct ContactPosition target;
                u32 angle;
                gRandomIndex = (gRandomIndex + 1) & 0x3FF;
                angle = (u8)((u16 *)RANDOM_TABLE_ADDR)[gRandomIndex];
                target = *(struct ContactPosition *)&gPlayers[0]->position;
                target.x += Math_ShiftTowardZero(gSineTable[angle], 3);
                target.z += Math_ShiftTowardZero(gSineTable[(angle + 64) & 255], 3);
                Bat_SetCurveEndpoints(actor, &target);
                Bat_AdvanceCurve(actor);
            }
        }
        if (actor->base.tracking.distance > 0xFDE8) {
            Bat_ResumeFlight(actor);
            actor->base.body.direction = actor->base.tracking.heading;
            bat->waitTimer = 0x1E;
            return;
        }
    }
    if (actor->base.stepDone) {
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, 4);
    } else {
        actor->base.stateTimer++;
    }
}

static void *sBatFlightBehaviors[] = {
    Bat_CirclePlayer,
    Bat_UpdateRetreat,
};

void Bat_InstallFlightBehaviors(struct RoomActor *actor)
{
    actor->behaviorCallbacks = sBatFlightBehaviors;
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
void Bat_UpdateFade(struct ChaseActor *actor)
{
    struct Bat *bat;
    if (SceneActor_ActionsBlocked((struct RoomActor *)actor))
        return;
    bat = actor->base.context;
    if (!Bat_TestFlags(bat, BAT_FLAG_APPEARING | BAT_FLAG_VANISHING))
        return;
    if (bat->fadeFrame <= 19) {
        SetDrawableAndShadow(actor, (bat->fadeFrame >> 2) & 1);
    } else if (bat->fadeFrame <= 29) {
        SetDrawableAndShadow(actor, (bat->fadeFrame >> 1) & 1);
    } else if (Bat_TestFlags(bat, BAT_FLAG_APPEARING)) {
        ActorStatus_ClearDrawableFlags(actor, 1);
        Bat_ClearFlags(bat, BAT_FLAG_APPEARING);
        ActorShadow_Enable(actor->base.shadow);
    } else {
        ActorStatus_SetDrawableFlags(actor, 1);
        Bat_ClearFlags(bat, BAT_FLAG_VANISHING);
        ActorShadow_Disable(actor->base.shadow);
    }
    bat->fadeFrame++;
}

void Bat_StartReturnCurve(struct ChaseActor *actor)
{
    struct ContactPosition position;
    gRandomIndex = (gRandomIndex + 1) & 1023;
    position = actor->base.previousPosition;
    Bat_StartCurve(actor, &position);
    SceneActorTerrain_EnterState(actor, 2, 0, 3);
    Bat_ClearFlags(actor->base.context, BAT_FLAG_DIVING);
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

void Bat_OnVisibilityCommand(struct ChaseActor *actor, const u16 *request)
{
    struct Bat *bat = actor->base.context;
    if (IsUnavailable(actor))
        return;
    if (!SceneActor_MaskedHalfword(0x4000, &actor->base.motionFlags))
        return;
    SceneActorPlacement_SetFlags(ROOM_ACTOR_PLACEMENT_HIDDEN, &actor->base);
    if (request[1] == 0) {
        if (!Bat_TestFlags(bat, BAT_FLAG_APPEARING)) {
            if (SceneActorVisibility_IsHidden(actor)) {
                bat->fadeFrame = 0;
                Bat_ClearFlags(bat, BAT_FLAG_HIDDEN | BAT_FLAG_VANISHING);
                Bat_SetFlags(bat, BAT_FLAG_APPEARING);
                Sound_PlaySong(0x21E);
            }
        }
    } else if (request[1] == 1) {
        if (!Bat_TestFlags(bat, BAT_FLAG_VANISHING)) {
            if (!SceneActorVisibility_IsHidden(actor)) {
                bat->fadeFrame = 0;
                Bat_ClearFlags(bat, BAT_FLAG_HIDDEN | BAT_FLAG_APPEARING);
                Bat_SetFlags(bat, BAT_FLAG_VANISHING);
                Sound_PlaySong(0x21E);
            }
        }
    } else {
        ActorStatus_SetDrawableFlags(actor, 1);
        ActorShadow_Disable(actor->base.shadow);
    }
}

u32 Trigger_ConsumePending(void *, u32);

/* Scripted state (2,0,3): fly back to where the bat was, then report done to the script. */

void Bat_UpdateScriptedReturn(struct ChaseActor *actor)
{
    struct Bat *bat = actor->base.context;
    if (SceneActorControl_TakeStateEntry(actor)) {
        /* the same bat; the ROM reads RoomActor.context again here */
        struct Bat *entering = actor->base.context;
        entering->curveProgress = 0;
        entering->swayStep = 1;
        Bat_StartReturnCurve(actor);
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        ZeroFill8(&entering->clearedPosition);
        SceneActorPlacement_SetFlags(ROOM_ACTOR_PLACEMENT_HIDDEN, &actor->base);
    }
    Bat_TickSway(actor);
    if (Bat_SteerToward(actor, &bat->curve,
                        Callback_InvokeActor(actor, actor->base.animationQuery.opaque))) {
        if ((u8)Bat_AdvanceCurve(actor)) {
            Trigger_ConsumePending(actor->base.receiver, 1);
            SceneActorTerrain_EnterState(actor, 2, 0, 2);
        }
    } else {
        actor->base.stateTimer++;
    }
}

void Bat_BeginScriptedWait(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        Trigger_ConsumePending(actor->base.receiver, 1);
        SceneActorPlacement_SetFlags(ROOM_ACTOR_PLACEMENT_HIDDEN, &actor->base);
    }
    actor->base.stateTimer++;
}

void SceneActorControl_WaitInState(struct ChaseActor *);
static void *sBatScriptedCallbacks[] = {
    SceneActorControl_WaitInState,
    NULL,
    Bat_BeginScriptedWait,
    Bat_UpdateScriptedReturn,
};

void Bat_InstallScriptedCallbacks(struct RoomActor *actor)
{
    actor->scriptedCallbacks = sBatScriptedCallbacks;
}

void Bat_UpdateVisibilityAndHeight(u8 *);

void SceneActorControl_DispatchControl(u8 *);

u32 Bat_OnUpdate(struct RoomActor *p)
{
    Bat_UpdateVisibilityAndHeight((void *)p);
    Callback_InvokeActor(p, p->stateCallbacks[p->state]);
    SceneActorControl_DispatchControl((void *)p);
    return 1;
}

void SceneActor_UpdateActiveCallbacks(u8 *);

u32 Bat_Update(struct RoomActor *p)
{
    p->tracking.target = &((struct PlayerSceneBody *)gPlayers[0])->scene.target;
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

u32 Bat_Destroy(struct RoomActor *actor)
{
    u8 *drawable = actor->drawable;
    u32 mask;
    u32 noTerrainOverlay;
    if (actor->drawableKind == 0)
        Sprite_Remove(drawable);
    else
        Anim_Remove(&((struct SceneActorAnimationTileDrawable *)drawable)->tile);
    Heap_Free(drawable);
    mask = 0x100;
    if (SceneActorChase_TestField(&actor->placementFlags, mask))
        SceneMessages_UnregisterReceiver(actor->receiver);
    if (actor->shadow[0] == 1)
        Shadow_Destroy(actor->shadow);
    mask = 0x2000000;
    noTerrainOverlay = actor->statusFlags & mask;
    if (noTerrainOverlay == 0)
        TerrainOverlay_QueueRemoveActor(&actor->body);

    SceneBody_Unregister(&actor->body);
    Collider_Remove(&actor->colliderA);
    SceneActorRegistry_UnlinkActor(actor);
    return 0;
}
