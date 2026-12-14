#include "scene/motion/scene_actor_knockback.h"
#include "scene/actor/scene_actor_action.h"
#include "scene/actor/scene_actor_status.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/collision/scene_actor_delayed_response.h"
#include "monsters/mimic.h"
#include "engine/math/math_shift.h"
#include "scene/actor/scene_actor_visibility.h"
#include "scene/motion/scene_actor_turn.h"
#include "scene/motion/scene_actor_terrain.h"
#include "engine/math/movement_curve.h"
#include "monsters/dog.h"
#include "scene/motion/scene_actor_chase.h"

static inline void clearRouteFlag(u32 *flags)
{
    u32 mask = ~0x1000000;
    *flags &= mask;
}

/* Action 0: on entry, clear the chase (gate, flags, any interaction, target) and stand closed
 * (onStanding, control 0); every frame look for the player (contactQuery, Mimic_LookForPlayer).
 * Measured: closed until the hit that took it below half health. */
void Mimic_WaitClosed(struct ChaseActor *actor)
{
    u32 mask;
    if (Chase_TakeArrived(actor)) {
        struct SceneActorChaseTracking *tracking;
        struct SceneActorRegistryControl *control;
        u16 *flags;
        actor->base.animationDurationScale = 0x40;
        actor->group.common.gate.flags = 0;
        actor->group.common.gate.counter = 0;
        flags = &actor->base.motionFlags;
        mask = ~0x380;
        mask &= *flags;
        *flags = mask;
        tracking = &actor->base.tracking;
        {
            s32 mask = ~0x18;
            mask &= tracking->flags;
            tracking->flags = mask;
        }
        control = &actor->group.common.control;
        if (SceneActorTurn_ActorFlags(actor, 0x200000)) {
            clearRouteFlag(&actor->base.statusFlags);
            {
                u32 mask = ~0x200;
                mask &= *flags;
                *flags = mask;
            }
            control->mode = 0;
            control->targetId = 0;
            control->timer = 0;
        }
        {
            u32 mask = ~0x400;
            mask &= *flags;
            *flags = mask;
        }
        actor->group.turn.turnsRemaining = 0xFF;

        tracking->target = NULL;
        SceneActorChase_SetControl(actor, actor->base.onStanding, MIMIC_CONTROL_CLOSED);
    }
    Callback_InvokeActor(actor, actor->base.contactQuery.opaque);
}

/* Action 2: open (onAlternateEntry, control 1), then leap (action 15). Measured: 18 frames. */
void Mimic_Open(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeStateEntry(actor)) {
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, MIMIC_CONTROL_OPEN);
    }
    if (actor->base.stepDone)
        Chase_SetBehavior(actor, MIMIC_ACTION_LEAP);
    else
        Callback_InvokeActor(actor, actor->base.contactQuery.opaque);
}

/* Action 17: drop the target, mark the way home, close and show the gave-up bubble (control
 * 0x25, Mimic_PlayGiveUp), then open (action 2) and leap home. */
void Mimic_GiveUpChase(struct ChaseActor *actor)
{
    u16 mask;
    if (Chase_TakeArrived(actor)) {
        struct Mimic *mimic;
        actor->base.tracking.target = NULL;
        mimic = actor->base.context;
        mask = MIMIC_FLAG_RETURN_HOME;
        mimic->flags |= mask;
        SceneActorChase_SetControl(actor, Mimic_PlayGiveUp, MIMIC_CONTROL_GIVE_UP);
    }
    if (actor->base.stepDone) {
        Chase_SetBehavior(actor, MIMIC_ACTION_OPEN);
    } else {
        Callback_InvokeActor(actor, actor->base.contactQuery.opaque);
    }
}

/* Action 15: one leap (control 0x23, Mimic_PlayLeap), then land (action 16). Measured: 24
 * frames. */
void Mimic_Leap(struct ChaseActor *actor)
{
    if (Chase_TakeArrived(actor))
        SceneActorChase_SetControl(actor, Mimic_PlayLeap, MIMIC_CONTROL_LEAP);
    if (actor->base.stepDone)
        Chase_SetBehavior(actor, MIMIC_ACTION_LAND);
    else {
        Callback_InvokeActor(actor, actor->base.contactQuery.opaque);
        SceneActorChase_SetActorFlags(actor, 0x2000);
    }
}

u8 SceneActorBehavior_RequestDescriptorTurn(void *, void *, u32, u32, s32);

static inline u8 Mimic_TestFlag(struct Mimic *context, u32 mask, u16 **flags)
{
    u16 *field = &context->flags;
    u32 value = *field & mask;
    *flags = field;
    if (value)
        return 1;
    return 0;
}

/* Action 16: land (control 0x24, Mimic_PlayLanding), stopping at the route goal. Then: back on
 * the home cell while returning, close (state 0, action 0); returning but elsewhere, leap again;
 * target gone, state 3 with the gate cleared; otherwise leap again (action 15). Measured: 18
 * frames, then another leap, for as long as the player was in reach. */
void Mimic_Land(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    struct Mimic *context = actor->base.context;
    if (Chase_TakeArrived(actor))
        SceneActorChase_SetControl(actor, Mimic_PlayLanding, MIMIC_CONTROL_LAND);
    if (SceneActorBehavior_RequestDescriptorTurn(actor, group->route, 32, 32, 0)) {
        actor->base.secondaryMotion.x = 0;
        actor->base.secondaryMotion.z = 0;
    }
    if (actor->base.stepDone) {
        u16 *flags;
        if (Mimic_TestFlag(context, MIMIC_FLAG_RETURN_HOME, &flags)) {
            if (context->originCell == actor->base.terrainCell) {
                u32 bit = 1;

                ((struct ChaseFlags40 *)flags)->bits &= ~bit;
                actor->base.state = 0;
                actor->base.phase = 0;
                actor->base.behavior = 0;
                actor->base.stateTimer = 0;
                actor->base.stateEntered = 1;
            } else
                Chase_SetBehavior(actor, MIMIC_ACTION_LEAP);
        } else if (Mimic_IsTargetGone(actor)) {
            Chase_SetState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
            SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
            group->common.gate.counter = 0;
        } else
            Chase_SetBehavior(actor, MIMIC_ACTION_LEAP);
    } else
        Callback_InvokeActor(actor, actor->base.contactQuery.opaque);
}

static inline u8 Mimic_FinishRoute(struct ChaseActor *actor, s32 result, void *route,
                                   struct ContactPosition *position, struct ContactPosition *target)
{
    if (!result) {
        SceneActorChase_ClearBits(&actor->base.motionFlags, 0x200);
        return 0;
    }
    result = Terrain_ApplyBlocked(route, position, target);
    if (result) {
        if (result != 2)
            Memory_Clear(&actor->base.body.motion, 8);
        return 1;
    }
    SceneActorChase_ClearBits(&actor->base.motionFlags, 0x200);
    return 0;
}

static inline void Mimic_SaveRouteControl(struct ChaseActor *actor, struct Mimic *mimic,
                                          struct SceneActorChaseGroup *group, u32 *flags)
{
    u8 outside = SceneActorAttachment_TestPositionWindow((void *)actor, &mimic->origin, 32, 32);
    if (!outside) {
        SceneActorChase_AndWordFlags(flags, ~0xc0);
        SceneActorDelay_Prepare(&group->response, actor->base.onAlternateEntry, 2, 30);
    } else {
        SceneActorChase_AndWordFlags(flags, ~0xC0);
        SceneActorDelay_Prepare(&group->response, actor->base.onStanding, 0, 30);
        SceneActorChase_ClearBits(&mimic->flags, MIMIC_FLAG_RETURN_HOME);
    }
    actor->base.animationDurationScale = 0x40;
}

/* Action 8 (low confidence: no caller was traced and it was not measured): after 30 frames,
 * mark the way home, show the gave-up bubble and wait in state 3 phase 1 before the delayed
 * restore; with the home reachable, the restore is the open (2) or, outside 32 of home, the
 * closed stand. */
void Mimic_ReturnAfterHit(struct ChaseActor *actor)
{
    struct Mimic *mimic = actor->base.context;
    if (SceneActorControl_TakeStateEntry(actor)) {
        actor->base.tracking.target = NULL;
        SceneActorKnockback_ResetTurn(actor);
    }
    if ((s32)actor->base.stateTimer > 30) {
        struct SceneActorChaseGroup *group = &actor->group;
        SceneActorChase_AndWordFlags(&actor->base.behaviorFlags, ~0x100);
        {
            struct Mimic *current = actor->base.context;
            u16 mask = MIMIC_FLAG_RETURN_HOME;
            struct SceneActorReactionMotionFlags *mode = (void *)&current->flags;
            mode->bits |= mask;
        }
        SceneActorAttachment_ReplaceResponseSlot(actor, 0, 2, actor->base.category);
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 1, 0);
        SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAfterDelay, 14);
        {
            void *route = actor->group.route;
            struct ContactPosition *position = &actor->base.body.position;
            s32 result = Nav_IsPositionInMesh(route, position, &mimic->origin);
            u32 *savedFlags = &actor->base.behaviorFlags;
            if (Mimic_FinishRoute(actor, result, route, position, &mimic->origin))
                Mimic_SaveRouteControl(actor, mimic, group, savedFlags);
        }
    } else {
        Callback_InvokeActor(actor, actor->base.contactQuery.opaque);
        actor->base.stateTimer++;
    }
}
void Mimic_WaitClosed(struct ChaseActor *);
void SceneActorRoute_UpdateTriggeredWaitPhase(struct ChaseActor *);
void Mimic_Open(struct ChaseActor *);
void SceneActorRoute_UpdateTimedPhase(struct ChaseActor *);
void SceneActorRoute_UpdateContactRecovery(struct ChaseActor *);
void SceneActorRoute_UpdateReturnEntry(struct ChaseActor *);
void SceneActorRoute_UpdateRouteCompletion(struct ChaseActor *);
void SceneActorRoute_UpdateDelayedEntry(struct ChaseActor *);
void SceneActorControl_UpdateContactWait(struct ChaseActor *);
void Mimic_Leap(struct ChaseActor *);
void Mimic_Land(struct ChaseActor *);
void Mimic_GiveUpChase(struct ChaseActor *);
static void *sMimicActionHandlers[] = {
    Mimic_WaitClosed,
    SceneActorRoute_UpdateTriggeredWaitPhase,
    Mimic_Open,
    SceneActorRoute_UpdateTimedPhase,
    NULL,
    SceneActorRoute_UpdateContactRecovery,
    SceneActorRoute_UpdateReturnEntry,
    SceneActorRoute_UpdateRouteCompletion,
    Mimic_ReturnAfterHit,
    SceneActorRoute_UpdateDelayedEntry,
    SceneActorControl_UpdateContactWait,
    NULL,
    NULL,
    NULL,
    NULL,
    Mimic_Leap,
    Mimic_Land,
    Mimic_GiveUpChase,
};

void Mimic_InstallActionTable(struct ChaseActor *actor)
{
    actor->base.actionCallbacks = sMimicActionHandlers;
}

s32 Mimic_PostUpdate(struct ChaseActor *actor)
{
    Mimic_GiveUpWhenGateExpires(actor);
    return 1;
}

/* Control 1 (onAlternateEntry): the chest opens with its attack collider on; done when the
 * animation ends. */

void Mimic_PlayOpen(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        SceneActorAnimation_SelectEntryFlags(
            &actor->base, MIMIC_ANIMATION_OPEN, Mimic_GetFlipForDirection(actor->base.body.direction));
        {
            struct ContactCollider *collider = &actor->base.colliderB;

            collider->flags &= ~CONTACT_COLLIDER_DISABLED;
        }
    }
    if (actor->base.restart)
        actor->base.stepDone = 1;
}

static inline void CellCenter(struct ContactPosition *out, u32 cell)
{
    s32 x = Mod(cell, ((struct SceneActorChaseTerrainGrid *)gTerrainMap->cells)->width);
    s32 z = Div(cell, ((struct SceneActorChaseTerrainGrid *)gTerrainMap->cells)->width);
    u8 *data;
    out->x = (x << 8) + 0x80;
    data = TerrainModifiers_FindCellOverride(cell, 1);
    if (data)
        data += 4;
    else
        data = gTerrainMap->cells + (cell * 4 + 12);
    out->y = (*data & 15) << 8;
    out->z = (z << 8) + 0x80;
}

static inline void Polar(struct ContactPosition *out, u32 angle, s32 speed)
{
    out->x = Math_ShiftTowardZero(gSineTable[(angle + 0x40) & 0xFF] * speed, 12);
    out->y = 0;
    out->z = Math_ShiftTowardZero(gSineTable[angle & 0xFF] * speed, 12);
}

static inline void RouteDelta(struct ContactPosition *out, struct ContactPosition *from,
                              struct SceneActorChaseGroup *group)
{
    MovementCurve_SubtractPositions(out, from,
                                    &((struct ChaseRouteProbe *)group->route)->destination);
}

static inline u8 Mimic_IsReturningHome(struct Mimic *mimic)
{
    u32 mask = MIMIC_FLAG_RETURN_HOME;
    if (mimic->flags & mask)
        return 1;
    return 0;
}

/* Control 0x23: one leap. First frame: route to the target (or home while returning); off the
 * middle of its cell by more than 0x40 across the heading, it first hops 4 toward the middle;
 * otherwise it leaps toward the route goal at leapSpeed - 2 plus 0-3, 24 up, sound 0x1B2.
 * Done when it lands (status 0x10). */
void Mimic_PlayLeap(struct ChaseActor *actor)
{
    struct Mimic *mimic = actor->base.context;
    struct SceneActorChaseGroup *group = &actor->group;
    struct ContactPosition point, delta;
    const u16 *samples = gRandomTable;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        s32 correcting;
        s32 speed;
        if (!Mimic_IsReturningHome(mimic)) {
            if (!Mimic_RouteToTarget(actor->base.context)) {
                Mimic_AbandonTarget(actor);
                return;
            }
        } else if (!Mimic_RouteHome(actor->base.context))
            return;
        CellCenter(&point, actor->base.terrainCell);
        MovementCurve_SubtractPositions(&point, &actor->base.body.position, &point);
        {
            s32 quadrant = ((actor->base.body.direction + 0x20) & 0xFF) >> 6;
            correcting = 0;
            switch (quadrant) {
                case 0:
                case 2:
                    if ((point.z < 0 ? -point.z : point.z) > 0x40) {
                        CellCenter(&point, actor->base.terrainCell);
                        point.x = actor->base.body.position.x;
                        correcting = 1;
                    }
                    break;
                case 1:
                case 3:
                    if ((point.x < 0 ? -point.x : point.x) > 0x40) {
                        CellCenter(&point, actor->base.terrainCell);
                        point.z = actor->base.body.position.z;
                        correcting = 1;
                    }
                    break;
            }
        }
        if (correcting) {
            MovementCurve_SubtractPositions(&delta, &actor->base.body.position, &point);
            speed = 4;
        } else {
            RouteDelta(&delta, &actor->base.body.position, group);
            gRandomIndex = (gRandomIndex + 1) & 1023;
            {
                u32 random = samples[gRandomIndex];
                s32 base = mimic->leapSpeed - 2;
                speed = base + (random & 3);
            }
        }
        actor->base.body.direction = Math_Atan2(delta.x, delta.z);
        Polar(&actor->base.secondaryMotion, actor->base.body.direction, speed);
        actor->base.secondaryMotion.y = 24;
        SceneActorAnimation_SelectEntryFlags(
            (void *)actor, MIMIC_ANIMATION_LEAP, Mimic_GetFlipForDirection(actor->base.body.direction));
        Sound_PlaySong(0x1B2);
        ActorShadow_Enable(actor->base.shadow);
    } else {
        u32 mask = 16;
        if (actor->base.statusFlags & mask)
            actor->base.stepDone = 1;
    }
}

/* Control 0x24: the landing animation, shut if the target is gone; the shadow goes until the
 * next leap. Done when the animation ends. */
void Mimic_PlayLanding(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        if (Mimic_IsTargetGone(&actor->base)) {
            SceneActorAnimation_SelectEntryFlags(
                &actor->base, MIMIC_ANIMATION_LAND_SHUT, Mimic_GetFlipForDirection(actor->base.body.direction));
        } else {
            SceneActorAnimation_SelectEntryFlags(
                &actor->base, MIMIC_ANIMATION_OPEN, Mimic_GetFlipForDirection(actor->base.body.direction));
        }
        ActorShadow_Disable(actor->base.shadow);
    }
    if (actor->base.restart)
        actor->base.stepDone = 1;
}

/* Control 0x26 (keyword 'f'): falls closed from heightOffset with the body collider off; on
 * landing (status 0x10) it stands closed (action 0). */
void Mimic_PlayDrop(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        SceneActorAnimation_SelectEntryFlags(
            actor, MIMIC_ANIMATION_CLOSED, Mimic_GetFlipForDirection(actor->base.body.direction));
        (&actor->base.colliderA)->flags |= CONTACT_COLLIDER_DISABLED;
    }
    {
        u32 mask = 0x10;
        if (actor->base.statusFlags & mask) {
            (&actor->base.colliderA)->flags &= 0xFFFB;
            SceneActorChase_SetControl(actor, actor->base.onStanding, MIMIC_CONTROL_CLOSED);
            SceneActorChase_SetBehavior(actor, MIMIC_ACTION_WAIT_CLOSED);
        }
    }
}

/* Control 0 (onStanding): a closed chest with the attack collider off. */
void Mimic_PlayClosed(struct ChaseActor *actor)
{
    struct ContactCollider *collider;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        SceneActorAnimation_SelectEntryFlags(
            actor, MIMIC_ANIMATION_CLOSED, Mimic_GetFlipForDirection(actor->base.body.direction));
        collider = &actor->base.colliderB;
        collider->flags |= CONTACT_COLLIDER_DISABLED;
    }
}

/* Control 0x25: closed; at frame 160 the gave-up bubble (event 2, docs/BUGS.md I7), done once
 * the bubble is gone. */
void Mimic_PlayGiveUp(struct ChaseActor *actor, s32 frame)
{
    struct ContactCollider *collider;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        SceneActorAnimation_SelectEntryFlags(
            actor, MIMIC_ANIMATION_CLOSED, Mimic_GetFlipForDirection(actor->base.body.direction));
        collider = &actor->base.colliderB;
        collider->flags |= CONTACT_COLLIDER_DISABLED;
    }
    if (frame == 160) {
        SceneActorAttachment_ReplaceResponseSlot(actor, 0, 2, actor->base.category);
    } else if (frame > 160) {
        if ((u8)ActorAttachment_IsUnavailable(actor->group.attachment))
            actor->base.stepDone = 1;
    }
}

static inline void ResetElapsed(struct DisplaySequenceState *sequence)
{
    sequence->elapsed = 0;
}

/* onDefeat: the defeat animation held on its first frame; from frame 20, sparks every 2 frames
 * and sound 0x16E every 4; after the 10/30 blink: withdrawn and hidden, the drop script, the
 * defeat script with 8 values, the Monster Book entry. Measured: 63 frames from health 0. */
void Mimic_UpdateDefeat(struct ChaseActor *actor, s32 frame)
{
    s32 values[8];
    struct ContactPosition range;
    struct ScriptUtilityArguments arguments;
    if (SceneActorReaction_TakePrepared(actor))
        SceneActorAnimation_SelectEntryFlags(
            &actor->base, MIMIC_ANIMATION_DEFEAT, Mimic_GetFlipForDirection(actor->base.body.direction));
    ResetElapsed(&((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence);
    if (frame <= 19)
        return;
    if (!(frame & 1)) {
        range.z = 128;
        range.x = 128;
        range.y = 64;
        SparkParticle_Spawn(&actor->base.body.position, 1, &range, 0, 0, 0, 2, 2);
        if (!(frame & 3))
            Sound_PlaySong(0x16E);
    }
    if (Sprite_BlinkUntilExpired(actor->base.drawable, frame, 10, 30)) {
        u16 script;
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
        SceneActorChase_SetState(actor, SCENE_ACTOR_STATE_WITHDRAWN, 0, SCENE_ACTOR_WITHDRAWN_HIDE_OFFSCREEN);
        ((struct ActorSprite *)actor->base.drawable)->flags |= 1;
        ActorShadow_Disable(actor->base.shadow);
        SceneActorBehavior_CallDropScript(actor);
        script = actor->base.defeatScript;
        if (script) {
            values[0] = actor->base.body.position.x;
            values[1] = actor->base.body.position.y;
            values[2] = actor->base.body.position.z;
            values[3] = actor->base.scriptArguments[0];
            values[4] = actor->base.scriptArguments[1];
            values[5] = actor->base.scriptArguments[2];
            values[6] = actor->base.hitOwners;
            values[7] = actor->base.body.id;
            arguments.count = 8;
            arguments.values = values;
            Script_Call(script, &arguments);
        }
        {
            if (!SceneActorChase_QueryMotionFlagComponent(actor, 0x4000) &&
                (u32)(actor->base.category - 11) > 2)
                Bestiary_UnlockEntry(
                    Bestiary_GetEntryForActor(actor->base.category, actor->base.paletteOffset));
        }
    } else if (SceneActorVisibility_IsHidden(actor))
        ActorShadow_Disable(actor->base.shadow);
    else
        ActorShadow_Enable(actor->base.shadow);
}

/* onReaction (a knockback hit): the hit animation while the knockback plays; then target the
 * player (in link play the nearest participant, else give up), face it and open (action 2);
 * with no target, close (action 0). */
void Mimic_RecoverFromHit(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        SceneActorAnimation_SelectEntryFlags(
            &actor->base, MIMIC_ANIMATION_HIT, Mimic_GetFlipForDirection(actor->base.body.direction));
        SceneActorChase_SetReactionFlags(actor, 0x10);
    }
    if (SceneActorDisplacement_Step(&actor->base) && actor->base.restart) {
        struct SceneActorChaseTracking *tracking;
        ActorStatus_ClearMotionFlags(actor, 0x20);
        if (SceneActorChase_Test(gEngineFlags, 0x4800)) {
            if (!SceneActorTarget_TrySelectNearestParticipant(actor)) {
                Mimic_AbandonTarget(actor);
                return;
            }
        } else {
            SceneActorChase_TrackPlayer(actor);
        }
        tracking = &actor->base.tracking;
        if (tracking->target) {
            struct ContactPosition delta;
            MovementCurve_SubtractPositions(&delta, &actor->base.body.position,
                                            &tracking->target->position);
            actor->base.body.direction = actor->base.tracking.heading = Math_Atan2(delta.x, delta.z);
            SceneActorChase_ArmGate(actor);
            SceneActorChase_ClearBits(&((struct Mimic *)actor->base.context)->flags, MIMIC_FLAG_RETURN_HOME);
            MonsterInit_SetTargetingFlags(tracking, 8);
            SceneActorChase_SetBehavior(actor, MIMIC_ACTION_OPEN);
        } else {
            SceneActorChase_SetBehavior(actor, MIMIC_ACTION_WAIT_CLOSED);
        }
    }
    SceneActorChase_SetActorFlags(actor, 0x2000);
}

/* routeReset: closed, flags cleared; in link play (engine flags 0x4800) its home becomes where
 * it stands. */
void Mimic_OnRouteReset(struct ChaseActor *actor)
{
    struct Mimic *mimic = actor->base.context;
    struct SceneActorControlMotionDrawable *drawable;
    mimic->timer = 0;
    mimic->flags = 0;
    if (SceneActorChase_Test(gEngineFlags, 0x4800)) {
        mimic->origin = actor->base.body.position;
        mimic->originCell = SceneActorTerrain_GetCellIndex(&actor->base.body.position);
    }
    SceneActorAnimation_SelectEntryFlags(&actor->base, MIMIC_ANIMATION_CLOSED,
                                         Mimic_GetFlipForDirection(actor->base.body.direction));
    drawable = actor->base.drawable;
    DisplaySequence_StepState(drawable, &drawable->sequence);
}

/* The attack collider touched something: remember it as the one to chase (spottedObjectId). */
void Mimic_OnAttackContact(u8 *unused, struct ContactCollider *obj, struct ChaseActor *actor)
{
    int mask;
    u32 *flags;
    if ((SceneActor_ActionsBlocked(actor) == 0) && (obj->contactFlags & 0xF)) {
        actor->base.spottedObjectId = obj->collisionId;
        flags = &actor->base.statusFlags;
        mask = 0xFEFFFFFF;
        *flags &= mask;
    }
}

void Mimic_OnBodyContact(void *source, s32 destination, void *actor)
{
    SceneActorReaction_HandleColliderContact(source, destination, actor);
}

void Mimic_InitProfile(struct ChaseActor *actor)
{
    actor->base.profileId = SceneActorProfiles_FindOrAdd(actor->base.category, 0);
}

/* After the control, each frame: when the chase gate (keyword 'l' third value) has run out
 * and no knockback is playing, drop the target and give up (action 17). */
void Mimic_GiveUpWhenGateExpires(struct ChaseActor *actor)
{
    u32 activeMask = 0x80;
    u32 mask;
    if (!(activeMask & actor->base.motionFlags))
        return;
    if (!actor->group.common.gate.counter && !(actor->base.motionFlags & 0x38)) {
        struct SceneActorChaseTracking *motion;
        struct SceneActorRegistryControl *control;
        motion = &actor->base.tracking;
        motion->target = NULL;
        actor->base.animationDurationScale = 0x40;
        actor->group.common.gate.flags = 0;
        actor->group.common.gate.counter = 0;
        mask = ~0x380;
        mask &= actor->base.motionFlags;
        actor->base.motionFlags = mask;
        {
            s32 mask = ~0x18;
            mask &= motion->flags;
            motion->flags = mask;
        }
        control = &actor->group.common.control;
        if (SceneActorTurn_ActorFlags(actor, 0x200000)) {
            SceneActorChase_ClearWordFlags(&actor->base.statusFlags, ROOM_ACTOR_STATUS_INTERACTING);
            {
                u32 mask = ~0x200;
                mask &= actor->base.motionFlags;
                actor->base.motionFlags = mask;
            }
            control->mode = 0;
            control->targetId = 0;
            control->timer = 0;
        }
        {
            u32 mask = ~0x400;
            mask &= actor->base.motionFlags;
            actor->base.motionFlags = mask;
        }
        actor->group.turn.turnsRemaining = 0xFF;
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
        SceneActorChase_SetBehavior(actor, MIMIC_ACTION_GIVE_UP);
    }
}

/* Attack collider 50x30x50 raised 40 (the lid), with attack record 0; body 80x120x80 raised 120. */
void Mimic_InitColliders(void *actor)
{
    struct ContactPosition bounds, offset;
    bounds.x = 50;
    bounds.y = 30;
    bounds.z = 50;
    offset.x = 0;
    offset.y = 40;
    offset.z = 0;
    SceneActorCollision_InitAttack(actor, &bounds, &offset, Mimic_OnAttackContact, 0, actor);
    bounds.x = 80;
    bounds.y = 120;
    bounds.z = 80;
    offset.x = 0;
    offset.y = 120;
    offset.z = 0;
    SceneActorCollision_InitBody(actor, &bounds, &offset, Mimic_OnBodyContact, actor);
}

static inline s32 Square(s32 x)
{
    return x * x;
}

/* A present player within 96 (squared 0x2400) pressing A, trying to open the chest, becomes the
 * target. */
u8 Mimic_FindPlayerOpening(struct ChaseActor *actor)
{
    s32 i = 0;
    u32 excluded = 8;
    struct ContactPosition difference;
    struct ContactPosition *delta = &difference;
    struct ContactPosition *position = &actor->base.body.position;
    struct Player **cursor = gPlayers;
    do {
        u32 indexOffset = i << 2;
        struct Player *player = *cursor;
        if (player && !(*(u32 *)((u32)gPlayerSlotStatus + indexOffset) & excluded)) {
            struct ContactPosition *source = &player->body.position;
            s32 x;
            s16 deltaZ;
            delta->x = (u16)source->x - (u16)position->x;
            delta->y = (u16)source->y - (u16)position->y;
            delta->z = (u16)source->z - (u16)position->z;
            x = Square(delta->x);
            deltaZ = delta->z;
            if (x + (Square(deltaZ)) <= 0x2400) {
                struct Player *nearby = *cursor;
                if (nearby->inputKeys->pressed & 1) {
                    actor->base.tracking.target = &((struct SceneActorChasePlayer *)nearby)->target;
                    return 1;
                }
            }
        }
        cursor++;
        i++;
    } while (i <= 3);
    return 0;
}

/* A route toward the target; in link play only to a player still present (slot flag 8 clear). */
u8 Mimic_RouteToTarget(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    struct SceneActorChaseTarget **slot;
    if (SceneActorChase_Test(gEngineFlags, 0x4800)) {
        struct SceneActorChaseTarget *partner;
        s32 index;
        partner = actor->base.tracking.target;
        slot = &actor->base.tracking.target;
        if (!partner) {
            return 0;
        }
        index = SceneActorChase_PlayerSlot(partner);
        if (index < 0) {
            return 0;
        }
        {
            u32 mask = 8;
            if (!(gPlayerSlotStatus[index] & mask))
                goto join;
            {
                return 0;
            }
        }
    } else {
        struct SceneActorChaseTarget *partner;
        partner = actor->base.tracking.target;
        slot = &actor->base.tracking.target;
        if (!partner)
            goto fail;
    }
join:
    if (SceneActorChase_TryRoute(actor, group->route, &actor->base.body.position,
                                 &(*slot)->position))
        return 1;
fail:
    return 0;
}

/* A route toward home; without one, give up (action 17). */
u8 Mimic_RouteHome(struct Mimic *mimic)
{
    u32 output;
    if (SceneActorChase_TryRoute(mimic, mimic->chase.group.route, &mimic->chase.base.body.position,
                                 &mimic->origin))
        output = 1;
    else {
        SceneActorChase_SetBehavior(mimic, MIMIC_ACTION_GIVE_UP);
        output = 0;
    }
    return output;
}

void Mimic_StartChase(struct ChaseActor *actor)
{
    struct Mimic *mimic;
    SceneActorChase_StartFindReaction(actor);
    mimic = actor->base.context;
    SceneActorChase_ClearBits(&mimic->flags, MIMIC_FLAG_RETURN_HOME);
}

/* Every quadrant has a case, but the switch keeps a default path that falls off the end with no
 * return statement; r0 still holds direction there, as in the ROM. */

u32 Mimic_GetFlipForDirection(s32 direction)
{
    switch (((direction + 16) & 255) >> 6) {
        case 0:
        case 2:
            return 0;
        case 1:
        case 3:
            return 1;
    }
}

/* Empty; nothing installs it. */

void Mimic_UpdateIdleState(void)
{
}

static inline u8 collisionMode(void)
{
    if (gEngineFlags & 0x4800)
        return 1;
    return 0;
}

static inline void setTargetFlags(struct ChaseActor *actor)
{
    u32 mask = 0x80;
    u16 *flags = &actor->base.reactionFlags;
    struct SceneActorChaseTracking *motion;
    mask |= *flags;
    *flags = mask;
    motion = &actor->base.tracking;
    {
        u32 mask = 0x10;
        mask |= motion->flags;
        motion->flags = mask;
    }
}

/* contactQuery, every frame (needs tracking flag 2): a thing the lid touched, a player opening
 * the chest (Mimic_FindPlayerOpening; alone, only within 0x200 vertically), or, after the first
 * notice (tracking flag 8), a reachable target nearer than tracking.limit. Each raises reaction
 * flag 0x80 and tracking flag 0x10, which lead to the reactionGate (Mimic_OnNotice). */
s32 Mimic_LookForPlayer(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    struct SceneActorChaseTarget *target;
    s32 height;
    if (!SceneActorChase_TrackingFlags(&actor->base.tracking, 2))
        return 0;
    if ((s32)actor->base.spottedObjectId > 0) {
        setTargetFlags(actor);
        actor->base.tracking.target =
            SceneActorContacts_FindObjectById((u16)actor->base.spottedObjectId);
        return 1;
    }
    if (collisionMode()) {
        if (Mimic_FindPlayerOpening(actor)) {
            setTargetFlags(actor);
            return 1;
        }
        if (Mimic_IsTargetGone(actor))
            return 0;
    } else {
        height = actor->base.body.position.y - gPlayers[0]->body.position.y;
        if (height < 0)
            height = -height;
        if (height > 0x200)
            return 0;
        if (Mimic_FindPlayerOpening(actor)) {
            setTargetFlags(actor);
            return 1;
        }
    }
    target = actor->base.tracking.target;
    if (!target)
        return 0;
    if (actor->base.tracking.distance < actor->base.tracking.limit &&
        Nav_IsPositionInMesh(group->route, &actor->base.body.position, &target->position) &&
        SceneActorChase_TrackingFlags(&actor->base.tracking, 8))
        setTargetFlags(actor);
    return 0;
}

static inline s32 motionSquared(struct ContactPosition *motion)
{
    return motion->x * motion->x + motion->y * motion->y + motion->z * motion->z;
}

/* reactionGate: once per chase (tracking flag 8). Moving or off the ground: start the chase;
 * still on the ground: the alert phase (phase 1, Mimic_WakeOnAlert). Measured: one frame in
 * phase 1, then the open. */
void Mimic_OnNotice(struct ChaseActor *actor)
{
    s32 lift;
    if (SceneActorChase_QueryMotionFlags(actor, 0x80)) {
        actor->group.common.gate.counter = actor->group.common.gate.duration;
        return;
    }
    if (SceneActorChase_TrackingFlags(&actor->base.tracking, 8))
        return;
    if (motionSquared(&actor->base.secondaryMotion) || (lift = (s16)actor->base.heightOffset)) {
        Mimic_StartChase(actor);
    } else {
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0x10);
        SceneActorChase_SetPhase(actor, 1, 0);
    }
    MonsterInit_SetTargetingFlags(&actor->base.tracking, 8);
}

/* No target, or its player is out (status 0x20000, ROOM_ACTOR_STATUS_INACTIVE's twin, or slot
 * flag 8). */
u8 Mimic_IsTargetGone(struct ChaseActor *actor)
{
    struct SceneActorChaseTarget *target = actor->base.tracking.target;
    if (target) {
        if (target->playerIndex <= 3) {
            struct Player *player = gPlayers[target->playerIndex];
            u32 mask = 0x20000;
            if (player->statusFlags & mask)
                return 1;
            {
                u32 mask8 = 8;
                if ((gPlayerSlotStatus[target->playerIndex]) & mask8)
                    return 1;
            }
        }
        return 0;
    }
    return 1;
}

s32 Mimic_OnBehaviorComplete(void)
{
    return 0;
}

void Mimic_AbandonTarget(struct ChaseActor *actor)
{
    SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, MIMIC_ACTION_GIVE_UP);
    SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0x10);
    actor->base.tracking.target = NULL;
    SceneActorKnockback_ResetTurn(actor);
}

/* Each hit: sound 0x211 (or 0x13E); a knockback hit (hit flags 0xC0000) plays the reaction
 * (control 0x12, Mimic_RecoverFromHit). Otherwise, with a target, it wakes (reaction flag 0x80)
 * while returning home or once health is below wakeHealth. Measured: hits from 570 to 445 and
 * 316 left it closed; the one to 204 (below 285) opened it. */
u8 Mimic_OnHit(struct ChaseActor *actor)
{
    struct Mimic *mimic = actor->base.context;
    if (actor->base.reactionSoundVariant == 0)
        Sound_PlaySong(0x211);
    else
        Sound_PlaySong(0x13E);
    if (actor->base.hitReactionFlags & 0xC0000) {
        SceneActorChase_SetControl(actor, actor->base.onReaction, 0x12);
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
        return 1;
    }
    SceneActorChase_ClearBits(&actor->base.motionFlags, 0x20);
    if (actor->base.tracking.target) {
        if (Mimic_IsReturningHome(actor->base.context)) {
            SceneActorChase_SetReactionFlags(actor, 0x80);
            SceneActorChase_ClearBits(&((struct Mimic *)actor->base.context)->flags, MIMIC_FLAG_RETURN_HOME);
        } else if (actor->base.health < mimic->wakeHealth) {
            SceneActorChase_SetReactionFlags(actor, 0x80);
            SceneActorChase_ClearBits(&((struct Mimic *)actor->base.context)->flags, MIMIC_FLAG_RETURN_HOME);
        }
    }
    return 0;
}

/* Alert phase 0: start the chase and open (action 2). */
void Mimic_WakeOnAlert(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeStateEntry(actor)) {
        Mimic_StartChase(actor);
        SceneActorChase_SelectState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, MIMIC_ACTION_OPEN);
        SceneActorChase_ResetStateEntry(actor);
    } else
        actor->base.stateTimer++;
}
static void *sMimicAlertHandlers[] = {
    Mimic_WakeOnAlert,
};

void Mimic_InstallAlertTable(struct ChaseActor *actor)
{
    actor->base.alertCallbacks = sMimicAlertHandlers;
}

s32 Mimic_OnUpdate(struct ChaseActor *actor)
{
    Callback_InvokeActor(actor, actor->base.stateCallbacks[actor->base.state]);
    SceneActorControl_DispatchControl(actor);
    Mimic_PostUpdate(actor);
    return 1;
}

s32 Mimic_Update(struct ChaseActor *actor)
{
    SceneActor_UpdateBehaviorCallbacks(actor);
    return 0;
}

s32 Mimic_Destroy(struct ChaseActor *actor)
{
    SceneActorEffects_ReleaseResources(actor);
    return 0;
}

static inline void MimicInit_InitializeBody(void *object, u32 *fill)
{
    struct ChaseActor *actor = object;
    struct SceneActorChaseGroup *group = &actor->group;
    struct SceneActorBody *body = &actor->base.body;
    struct ContactPosition origin;
    s32 mode, secondLimit, firstLimit, gateDuration, variant;
    struct SceneActorRegistryRoute *route;
    actor->base.behaviorFlags = 0;
    actor->base.statusFlags = 0;
    actor->base.enabled = 0;
    actor->base.bounceTenths = 8;
    actor->base.placementFlags = MonsterInit_ReadKeywordHalfword('M', 0);
    actor->base.animationDurationScale = 0x40;
    MonsterInit_ClearPosition(fill, &origin);
    mode = Script_GetKeywordValue('N', 0);

    MonsterInit_ReadAttacks(actor);

    if (Script_SeekToKeyword('l')) {
        firstLimit = MonsterInit_ReadWord(0x12C);
        secondLimit = MonsterInit_ReadWord(0x12C);
        gateDuration = MonsterInit_ReadWord(0x12C);
    } else {
        firstLimit = 0;
        secondLimit = 0;
        gateDuration = 0;
    }
    MonsterInit_InitializeGate(&group->common.gate, gateDuration);
    MonsterInit_ReadRange(&group->common.control);
    MonsterInit_ReadTargeting(&actor->base.tracking);
    if (Script_GetKeywordValue('b', 0))
        MonsterInit_SetStatusFlags(actor, 0x200);
    actor->base.findScript = MonsterInit_ReadKeywordHalfword('F', 0);
    actor->base.scriptId = MonsterInit_ReadKeywordHalfword('R', 0);

    if (Script_SeekToKeyword('A')) {
        MonsterInit_SetInitialHealth(actor, MonsterInit_ReadHalfword(0));
        group->halfHealth = MonsterInit_Half(MonsterInit_GetInitialHealth(actor));
        actor->base.bodyPower = MonsterInit_ReadByte(0);
        actor->base.defense = MonsterInit_ReadByte(0);
        actor->base.contactReward = MonsterInit_ReadByte(0);
        actor->base.bodyAttributes = MonsterInit_ReadHalfword(0);
        actor->base.bodyWeakness = MonsterInit_ReadHalfword(0);
    }

    MonsterInit_InitializeHealth(actor, MonsterInit_GetInitialHealth(actor), firstLimit, secondLimit);

    if (Script_SeekToKeyword('X')) {
        actor->base.experience = MonsterInit_ReadWord(0);
        actor->base.fieldA1 = MonsterInit_ReadByte(0);
    }
    actor->base.hudKind = MonsterInit_ReadKeywordHalfword('K', 2);
    variant = (s16)Script_GetKeywordValue('V', -1);
    if (variant < 0)
        variant = 0xFFFF;
    actor->base.hudLabel = variant;
    if (Script_GetKeywordValue('H', 0))
        MonsterInit_SetStatusFlags(actor, 0x800);
    if (Script_GetKeywordValue('L', 0))
        MonsterInit_SetStatusFlags(actor, 0x8000);

    SceneBody_Init(body, mode, &origin, 0, 4, actor);
    route = &group->homeRoute;
    if (MonsterInit_ReadRoute(actor, group, route)) {
        MonsterInit_SnapToRoute(&actor->base.body.position, route);
        MonsterInit_DrawablePosition(actor);
        actor->base.body.direction = Route_GetCurrentPointFacing(route);
    }

    if (MonsterInit_TestMotionFlags(actor, 0x200))
        TargetRegistry_RegisterActor(&group->common.motionTarget, body,
                                     SceneActorReaction_SetMotionMode);
    SceneBody_SetSprite(body, MonsterInit_GetDrawableKind(actor) == 0 ? actor->base.drawable : 0);
    if (MonsterInit_GetCategory(actor) == MONSTER_CATEGORY_DOG)
        SceneBody_SetMovementProbe(body, ((struct Mimic *)actor)->chase.base.movementProbe, 0x3C,
                                   0x3C);
    else
        SceneBody_SetMovementProbe(body, ((struct Mimic *)actor)->chase.base.movementProbe, 0x40,
                                   0x40);

    group->common.bodyId = actor->base.body.id;
    group->common.bodyPosition = &actor->base.body.position;
}

static inline void MimicInit_InstallCompletionCallbacks(struct ChaseActor *actor)
{
    actor->base.onMessage = SceneActorScript_OnCommand;
    actor->base.update = (SceneActorResultCallback)Mimic_Update;
    actor->base.destroy = (SceneActorResultCallback)Mimic_Destroy;
}

static inline void MimicInit_SetPaletteBank(struct ChaseActor *actor, u16 palette)
{
    actor->base.paletteBank = palette;
}

static inline void MimicInit_InstallRoutes(struct ChaseActor *actor)
{
    actor->base.routeReset = Mimic_OnRouteReset;
    actor->base.reactionGate = Mimic_OnNotice;
}

static inline void MimicInit_InitializeTerrainCell(struct ChaseActor *actor, s32 cell)
{
    actor->base.terrainCell = cell;
    actor->base.previousTerrainCell = cell;
}

/* Builds a Mimic from its placement script: the shared keywords (MimicInit_InitializeBody, a copy
 * of the Dog's), then 'd' heading, 's' leapSpeed, 'p' home, 'C' palette (0x304), 'S' hidden,
 * 'f' drop height. wakeHealth is half the starting health. It starts closed (action 0). */
s32 Mimic_Init(void *object)
{
    struct Mimic *mimic = object;
    struct ChaseActor *actor = object;
    struct SceneActorChaseGroup *group = &mimic->chase.group;
    struct SceneActorBody *body = &mimic->chase.base.body;
    // concession-ok(const-local): Both CpuSet fills read the same fixed source word.
    u32 zero;
    struct ContactPosition widgetOrigin;
    u32 hidden;
    s32 lift;

    SceneActorRegistry_SetObjectContext(actor, actor, 0, 1);
    MonsterInit_SetCategory(actor, MONSTER_CATEGORY_MIMIC);
    Mimic_InitProfile(actor);
    if (actor->base.drawableKind == 0) {
        u8 *heap;
        actor->base.drawable = Heap_Alloc(0x5C);
        Memory_Clear(actor->base.drawable, 0x5C);
        heap = MonsterInit_Drawable(actor);
        MonsterInit_InitializeSprite(heap, 0x3876, 0x9AF2);
        if (MonsterInit_GetCategory(actor) == MONSTER_CATEGORY_LUN || MonsterInit_GetCategory(actor) == MONSTER_CATEGORY_GHOST) {
            u8 *priority = &((struct ActorSprite *)heap)->priority;
            *priority = 1;
        }
        actor->base.body.direction = 0;
    } else {
        u8 *heap;
        actor->base.drawable = Heap_Alloc(0x80);
        Memory_Clear(actor->base.drawable, 0x80);
        heap = MonsterInit_Drawable(actor);
        MonsterInit_ClearPosition(&zero, &widgetOrigin);
        MonsterInit_InitializeWidget(heap, 0xCB05, 0x3876, &widgetOrigin);
        actor->base.animationIndex = 0xFF;
    }
    MimicInit_InitializeBody(mimic, &zero);
    mimic->wakeHealth = MonsterInit_GetHealth(actor) >> 1;
    actor->base.body.direction = Script_GetKeywordValue('d', 0);
    mimic->leapSpeed = Script_GetKeywordValue('s', 10);
    if (Script_SeekToKeyword('p')) {
        actor->base.body.position.x = MonsterInit_ReadHalfword(0);
        actor->base.body.position.y = MonsterInit_ReadHalfword(0);
        actor->base.body.position.z = MonsterInit_ReadHalfword(0);
        MimicInit_InitializeTerrainCell(actor, MonsterInit_CellIndex(&actor->base.body.position));
        actor->base.groundHeight = MonsterInit_TerrainHeight(MonsterInit_GetTerrainCell(actor),
                                                             &actor->base.body.position);
        actor->base.heightOffset = 0;
        actor->base.body.position.y = actor->base.groundHeight;
        MonsterInit_DrawablePosition(actor);
    }
    mimic->origin = actor->base.body.position;
    mimic->originCell = actor->base.terrainCell;
    MonsterInit_ReadPalette(actor, 0x304, 0x192);
    MimicInit_SetPaletteBank(actor, 0x306);
    Mimic_InitColliders(actor);
    MonsterInit_InstallOpaqueContactCallbacks(
        actor, Mimic_OnUpdate, 0, 0, Mimic_PlayOpen,
        Mimic_PlayClosed, 0, Mimic_RecoverFromHit, Mimic_UpdateDefeat,
        SceneActorReaction_OnEnemyDefault, Mimic_LookForPlayer,
        SceneActorTarget_ResolvePendingObject, SceneActorReaction_ResolvePlacementDamage,
        Mimic_OnHit);
    MonsterInit_InitializeGroupWithBounds(group, &mimic->routeProbe, &mimic->destination, 0,
                                          0, Mimic_OnBehaviorComplete, 0, 1, body);
    MimicInit_InstallRoutes(actor);
    MonsterInit_SetBehaviorFlags(actor, 0x400200);
    MonsterInit_SetStatusFlags(actor, 8);
    MonsterInit_SetMotionFlags(actor, 0x40);
    SceneActorBehavior_InitializeShadow(actor);
    SceneActorTerrain_ReadScriptParameters(actor);
    hidden = 0;
    if (MonsterInit_TestMotionFlags(actor, 4)) {
        MonsterInit_SetStatusFlags(actor, 0x2000);
        hidden = 1;
    }
    if (hidden != 1) {
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, MIMIC_ACTION_WAIT_CLOSED);
        SceneActorChase_SetControl(actor, MonsterInit_GetStandingControl(actor), MIMIC_CONTROL_CLOSED);
    }
    MonsterInit_InitializeRegion(actor);
    if (MonsterInit_TestMotionFlags(actor, 0x40))
        MonsterInit_MaskColliderFlags(&actor->base.colliderA, ~0x100);
    if (Script_GetKeywordValue('S', 0) != 0 || !MonsterInit_IsInCurrentRegion(actor))
        SceneActorPlacement_HideActor(actor, 0);
    SceneActorAnimation_SelectDirectionalEntry(actor, MIMIC_ANIMATION_CLOSED);
    if (actor->base.drawableKind == 0)
        DisplaySequence_Step(actor->base.drawable);
    else
        Anim_Step(&((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile,
                  actor->base.drawable);
    MonsterInit_ClearReceiver(actor);
    lift = Script_GetKeywordValue('f', 0);
    if (lift) {
        actor->base.heightOffset = lift;
        SceneActorChase_SetControl(actor, Mimic_PlayDrop, MIMIC_CONTROL_DROP);
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
    }
    SceneActorBehavior_InstallCallbackTables(actor);
    Mimic_InstallActionTable(actor);
    Mimic_InstallAlertTable(actor);
    actor->base.bounceTenths = 0;
    MonsterInit_SaveControl(MonsterInit_SavedControlOf(actor), actor);
    MimicInit_InstallCompletionCallbacks(actor);
    if (!SceneActorRegistry_LinkActor(actor))
        return -1;
    return 0;
}

void Mimic_Create(void)
{
    u8 *mimic = Heap_Alloc(sizeof(struct Mimic));
    if (mimic != 0) {
        Memory_Clear(mimic, sizeof(struct Mimic));
        if (Mimic_Init(mimic) < 0) {
            Mimic_Destroy(mimic);
            Heap_Free(mimic);
        }
    }
}
