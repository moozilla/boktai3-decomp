#include "global.h"
#include "player/target_registry/target_registration.h"
#include "scene/actor/scene_actor_reaction.h"
#include "scene/motion/scene_actor_terrain.h"
#include "monsters/golem/golem.h"
#include "scene/motion/scene_actor_chase_reaction.h"
#include "player/player.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "scene/collision/scene_actor_delayed_response.h"
#include "scene/actor/scene_actor_reset.h"
#include "scene/collision/scene_body_api.h"
#include "engine/video/render.h"
#include "engine/engine_globals.h"
#include "engine/video/display_sequence_inline.h"
#include "monsters/scene_actor_init_primitives.h"
#include "monsters/scene_actor_init_group.h"
#include "scene/actor/scene_actor_init_dispatch.h"
#include "monsters/scene_actor_init_graphics.h"
#include "scene/motion/scene_actor_chase.h"

/* Golem: begin a roll: wind up, line the roll up with the grid (Golem_AlignRollTarget), then roll (GOLEM_BEHAVIOR_ROLL). */

u8 Golem_InvokeEnabledBehavior(struct ChaseActor *actor);

void Golem_BeginRollWindup(void);

void Golem_UpdateRolling(void);

void Golem_CenterPositionInCell(struct ContactPosition *);

s32 Golem_AlignRollTarget(struct Golem *golem);

s32 Math_Atan2(s32, s32);

void Golem_BeginRoll(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    struct Golem *body = actor->base.context;
    struct ContactPosition center;
    struct ContactPosition diff;
    if (Chase_TakeArrived(actor)) {
        SceneActorChase_SetControl(actor, Golem_BeginRollWindup, 0x25);
        actor->base.body.direction = actor->base.tracking.heading;
        actor->base.stepDone = 0;
        body->dashMeter = 0;
    }
    if (Golem_InvokeEnabledBehavior(actor))
        return;
    if (actor->base.stepDone) {
        SceneActorChase_SnapToRoute(group->destination, &group->homeRoute);
        group->destination->pad = 0;
        body->stopPhase = 0;
        body->stamina = 0x78;
        body->pursuitFrames = 0;
        body->settleSpeed = 2;
        body->speed = 0;
        body->rollTarget = body->targetDestination;
        SceneActorTerrain_GetCenter(actor->base.terrainCell, &center);
        Golem_CenterPositionInCell(&center);
        SceneActorTerrain_Subtract(&diff, &actor->base.body.position, &center);
        if (diff.x * diff.x + diff.z * diff.z < 0x400)
            Golem_AlignRollTarget(body);
        else {
            struct ChaseRouteProbe *route = group->route;
            u8 angle;
            route->destination = center;
            SceneActorTerrain_Subtract(&diff, &center, &actor->base.body.position);
            angle = ((Math_Atan2(diff.x, diff.z) + 0x20) & 0xFF) >> 6 << 6;
            actor->base.body.direction = angle;
            body->rollHeading = angle;
        }
        SceneActorChase_SetControl(actor, Golem_UpdateRolling, 0x23);
        SceneActorChase_SetPhase(actor, 2, GOLEM_BEHAVIOR_ROLL);
    } else
        actor->base.stateTimer++;
}

void Golem_UpdateRollWindup(void);

void Golem_WindUpThenRoll(struct ChaseActor *actor)
{
    u8 busy;
    if (Chase_TakeArrived(actor)) {
        SceneActorChase_SetControl(actor, Golem_UpdateRollWindup, 0x22);
        actor->base.stepDone = 0;
    }
    busy = Golem_InvokeEnabledBehavior(actor);
    if (busy)
        return;
    if (actor->base.stepDone) {
        SceneActorChase_SetControl(actor, Golem_UpdateRolling, 0x23);
        SceneActorChase_SetPhase(actor, 2, GOLEM_BEHAVIOR_ROLL);
    } else
        actor->base.stateTimer++;
}

// confidence=low: existing Golem state interpretation retained.

void Golem_AccelerateForTerrain(struct ChaseActor *);

u8 Actor_StepTowardTargetAxis(struct ChaseActor *, void *, u32, u32, s32, u32);

s32 SceneActorTerrain_CompareNeighborHeight(s32, u32, u32);

void Skeleton_StepPosition(struct ContactPosition *, u32);

void Golem_UpdateSlideToStop(void);

void Golem_UpdateRollStop(void);

void Golem_UpdateTurnStop(void);

static inline u8 Golem_HasRouteFlag(const struct Golem *body, u32 flag)
{
    return SceneActorChase_Test(body->golemFlags, flag);
}

static inline u32 IsDazzled(struct Player *player)
{
    return SceneActorChase_Bits32(&player->statusFlags, 0x20000);
}

static inline s32 Wrap(s32 d)
{
    if (d > 128)
        d -= 256;
    else if (d < -128)
        d += 256;
    return d;
}

/* Start behavior BEHAVIOR of the current state on the next update. */

static inline void Golem_SetBehavior(void *object, u32 behavior)
{
    struct ChaseActor *actor = object;
    actor->base.behavior = behavior;
    actor->base.stateTimer = 0;
    actor->base.stateEntered = 1;
}

/* Turned too far off the charge heading: face the new direction and spend 10 stamina; out of
 * stamina, stop the charge (behavior 3), else aim at the route's home and recover (behavior 2). */

static inline void Golem_TurnAway(struct Golem *body)
{
    body->slideDirection = body->previousHeading;
    ((struct ChaseActor *)body)->base.body.direction = body->previousHeading;
    body->stamina -= 10;
    if (body->stamina <= 0) {
        SceneActorChase_SetControl(body, Golem_UpdateRollStop, 0x27);
        Golem_SetBehavior(body, GOLEM_BEHAVIOR_END_ROLL);
        return;
    }
    body->rollTarget = ((struct ChaseRouteProbe *)body->chase.group.route)->destination;
    {
        void *target = Golem_UpdateTurnStop;
        SceneActorChase_SetControl(body, target, 0x26);
    }
    Golem_SetBehavior(body, GOLEM_BEHAVIOR_DASH_OR_ROLL);
}

/* Slide to a stop (control 0x2B) for 30 stamina, then decide in behavior 7. */

static inline void Golem_BeginSlideStop(struct Golem *body)
{
    body->stamina -= 30;
    body->slideDirection = body->previousHeading;
    SceneActorChase_SetState((struct ChaseActor *)body, 0, 2, GOLEM_BEHAVIOR_DASH_OR_RECENTER);

    {
        void *target = Golem_UpdateSlideToStop;
        SceneActorChase_SetControl(body, target, 0x2B);
    }
}

static inline s32 Golem_TurnGap(u8 desired, const u8 *facing)
{
    s32 d = Wrap(desired - *facing);
    if (d < 0)
        d = -d;
    return d;
}

static inline void Golem_Retarget(struct ChaseActor *actor, struct Golem *body)
{
    s32 d = Wrap(actor->base.tracking.heading - body->rollHeading);
    if ((d < 0 ? -d : d) <= 15 && actor->base.terrainCell != actor->base.previousTerrainCell) {
        body->rollTarget = body->targetDestination;
        Golem_AlignRollTarget(body);
    }
}

static inline s32 Golem_DifferenceHeading(const struct ContactPosition *v)
{
    return Math_Atan2(v->x, v->z);
}

/* Roll along the cell grid at the target. Reaching the cell it rolls to, or a dazzled target,
 * ends in a slide (Golem_BeginSlideStop, behavior 7); turning more than 31 off the roll line
 * costs 10 stamina (Golem_TurnAway, behavior 2); out of stamina, restore control after a delay
 * and chase the player or walk back along the route. Measured (docs/subsystems/monsters.md). */

void Golem_Roll(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    struct Golem *body = actor->base.context;
    struct ContactPosition diff;
    void *route;
    if (Chase_TakeArrived(actor))
        body->stopSoundPending = 1;
    if (Golem_InvokeEnabledBehavior(actor))
        return;
    if (body->stopSoundPending == 1 && body->speed == 0) {
        SceneActorPlacement_PlayVariantEventSound((void *)actor, 4);
        body->stopSoundPending = 0;
    }
    Golem_AccelerateForTerrain(actor);
    if (SceneActorChase_Test(gEngineFlags, 0x4800)) {
        s32 index;
        if (!actor->base.tracking.target)
            goto route;
        index = SceneActorChase_PlayerSlot(actor->base.tracking.target);
        if (index < 0)
            goto route;
        if (IsDazzled(gPlayers[index])) {
            if (!(Golem_HasRouteFlag(body, 0x80000))) {
                Golem_BeginSlideStop(body);
                return;
            }
        }
    } else if (IsDazzled(gPlayers[0])) {
        if (!(Golem_HasRouteFlag(body, 0x80000))) {
            Golem_BeginSlideStop(body);
            return;
        }
    }
route:
    route = group->route;
    if (*(u16 *)route & 4) {
        if (Actor_StepTowardTargetAxis(actor, route, 24, 24, body->speed, 0)) {
            s32 distance;
            s32 headingError;
            body->rollTarget = body->targetDestination;
            SceneActorTerrain_Subtract(&diff, &body->rollTarget, &actor->base.body.position);
            distance = diff.x * diff.x + diff.z * diff.z;
            {
                u8 *facing = &body->rollHeading;
                body->stopSoundPending = 1;
                headingError = Wrap(actor->base.tracking.heading - *facing);
            }
            if (headingError < 0)
                headingError = -headingError;
            if (headingError <= 15 && distance <= 0xFFFE && body->speed > 199) {
                Golem_BeginSlideStop(body);
                return;
            }
            {
                u32 facing = body->rollHeading;
                s32 targetError = Wrap(Golem_DifferenceHeading(&diff) - facing);
                targetError = targetError < 0 ? -targetError : targetError;
                if (targetError <= 15) {
                    u32 cell = SceneActorChase_CellAt(&body->rollTarget);
                    u32 height = SceneActorTerrain_GetCell(cell)->shapeAndHeight & 15;
                    u32 direction = ((body->rollHeading + 0x20) & 0xFF) >> 6;
                    if (!SceneActorTerrain_CompareNeighborHeight(cell, height, direction))
                        Skeleton_StepPosition(&body->rollTarget, direction);
                    Golem_AlignRollTarget(body);
                } else if ((u32)(targetError - 0x34) <= 0x18)
                    Golem_AlignRollTarget(body);
            }
            if (Golem_TurnGap(body->previousHeading, &body->rollHeading) > 31) {
                Golem_TurnAway(body);
                return;
            }
            SceneActorTerrain_Subtract(&diff, &actor->base.tracking.target->position,
                                       &actor->base.body.position);
            distance = diff.x * diff.x + diff.z * diff.z;
            if (distance <= 0xFFFE && body->speed > 199) {
                if (SceneActorChase_Test(gEngineFlags, 0x4800)) {
                    s32 index;
                    if (!actor->base.tracking.target)
                        goto recover;
                    index = SceneActorChase_PlayerSlot(actor->base.tracking.target);
                    if (index < 0)
                        goto recover;
                    if (IsDazzled(gPlayers[index]))
                        goto recover;
                    body->dashMeter = 400;
                } else {
                    if (IsDazzled(gPlayers[0]))
                        goto recover;
                    body->dashMeter = 400;
                }
            }
        recover:
            Golem_BeginSlideStop(body);
            return;
        }
        Golem_Retarget(actor, body);
        if (Golem_TurnGap(body->previousHeading, &body->rollHeading) > 31) {
            Golem_TurnAway(body);
            return;
        }
    } else {
        if (Actor_StepTowardTargetAxis(actor, route, 24, 24, body->speed, 0)) {
            body->rollTarget = body->targetDestination;
            Golem_AlignRollTarget(body);
        } else
            Golem_Retarget(actor, body);
        if (Golem_TurnGap(body->previousHeading, &body->rollHeading) > 31) {
            Golem_TurnAway(body);
            return;
        }
    }
    if (body->stamina > 0)
        goto advance;
    SceneActorAnimation_SelectDirectionalEntry((void *)actor, GOLEM_ANIMATION_STAND);
    SceneActorChase_SelectState(actor, 3, 1, 0);
    SceneActorChase_ResetStateEntry(actor);
    SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAfterDelay, 0xE);
    {
        u16 *flags = SceneActorChase_MotionFlagsOf(actor);
        s32 mask = ~0x100;
        *flags = mask & *flags;
    }
    if (SceneActorChase_MotionFlags(actor, 0x80)) {
        SceneActorDelay_Prepare(&group->response, group->common.gate.control, 12, 30);
        if (!SceneActorChase_Arrive(actor))
            return;
        actor->base.animationDurationScale = 0x20;
        goto advance;
    } else {
        SceneActorChase_SetActorFlags(actor, 0x10);
        actor->base.animationDurationScale = 0x40;
        SceneActorDelay_Prepare(&group->response, actor->base.onAlternateEntry, 7, 60);
        SceneActorChase_SnapToRoute(group->destination, &group->homeRoute);
        group->destination->pad = 1;
        if (!SceneActorChase_TryRoute(actor, group->route, &actor->base.body.position,
                                      group->destination)) {
            Callback_InvokeActor(actor, group->fallback);
            return;
        }
    }
advance:
    body->pursuitFrames++;
    actor->base.stateTimer++;
}

/* Golem: build up charge while the target player is not dazzled; charge at the partner when ready and in reach (kind 0x28), else approach (kind 0x23) (tentative) */

u8 Terrain_IsSegmentBelowHeightLimit(void *, void *, u32, u32);

void Golem_UpdateDashWindup(void);

static inline u8 Test(u32 value, u32 mask)
{
    if (value & mask)
        return 1;
    return 0;
}

/* Player slot of an actor (byte +8), or -1 when it is not a player (> 3). */

/* Charge up while the target player is not dazzled (flag 0x20000): the target is the partner's
 * player slot in co-op modes, else player 0. The charge grows faster the closer the body. */

static inline void Golem_FillDashMeter(void *context)
{
    struct Golem *body = context;
    struct Player *player;
    if (Test(gEngineFlags, 0x4800)) {
        struct SceneActorChaseTarget *partner = body->chase.base.tracking.target;
        s32 index;
        if (!partner)
            goto charge;
        index = SceneActorChase_PlayerSlot(partner);
        if (index < 0)
            goto charge;
        player = gPlayers[index];
    } else
        player = gPlayers[0];
    if (IsDazzled(player))
        return;
charge: {
    if (SceneActorChase_QueryMotionFlags((struct ChaseActor *)body, 0x80)) {
        s32 gain = 0x400000 - body->chase.base.tracking.distance;
        u16 *charge;
        if (gain < 0)
            gain = 0;
        charge = &((struct Golem *)context)->dashMeter;
        *charge += gain >> 16;
        if (*charge > 400)
            *charge = 400;
    }
}
}

/* Can the body charge at its partner: enough stored charge, closer than its range, in reach? */

static inline s32 Golem_CanDash(void *ctx)
{
    struct Golem *body = ctx;
    u8 *pos = (u8 *)&body->chase.base.body;
    u8 ready;
    if (!body->chase.base.tracking.target)
        return 0;
    ready = 0;
    if (body->chase.base.paletteOffset == 0) {
        if (body->dashMeter > 399)
            ready = 1;
    } else if (body->dashMeter > 199)
        ready = 1;
    if (ready && body->chase.base.tracking.distance < body->chase.base.tracking.limit &&
        Terrain_IsSegmentBelowHeightLimit(pos + 0xC, &body->chase.base.tracking.target->position,
                                          10, 256))
        return 1;
    return 0;
}

void Golem_DashOrRoll(struct ChaseActor *actor)
{
    struct Golem *body = actor->base.context;
    if (Chase_TakeArrived(actor))
        actor->base.stepDone = 0;
    if (Golem_InvokeEnabledBehavior(actor))
        return;
    if (actor->base.stepDone) {
        Golem_FillDashMeter(body);
        if (Golem_CanDash(body)) {
            SceneActorChase_SetControl(actor, Golem_UpdateDashWindup, 0x28);
            SceneActorChase_SetPhase(actor, 2, GOLEM_BEHAVIOR_DASH_WINDUP);
            return;
        }
        SceneActorChase_SetControl(actor, Golem_UpdateRolling, 0x23);
        SceneActorChase_SetPhase(actor, 2, GOLEM_BEHAVIOR_ROLL);
    } else
        actor->base.stateTimer++;
}

u8 SceneActorTarget_TrySelectNearestParticipant(struct ChaseActor *);

static inline void Golem_SetRouteFlags(u32 *field, u32 bits)
{
    *field = bits | *field;
}

/* Restore pursuit or a home route when the active control completes. */

void Golem_EndRoll(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    SceneActorControl_TakeStateEntry(actor);
    if (Golem_InvokeEnabledBehavior(actor))
        return;
    if (actor->base.stepDone) {
        SceneActorChase_SetState(actor, 3, 1, 0);
        SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAfterDelay, 14);
        ProximityVolume_TranslateBounds(group->route, &actor->base.body.position);
        if (SceneActorChase_MotionFlags(actor, 0x80)) {
            SceneActorDelay_Prepare(&group->response, group->common.gate.control, 12, 30);
            if (SceneActorChase_Test(gEngineFlags, 0x4800)) {
                if (!SceneActorTarget_TrySelectNearestParticipant(actor))
                    return;
            } else
                SceneActorChase_TrackPlayer(actor);
            if (SceneActorChase_Arrive(actor))
                actor->base.animationDurationScale = 0x20;
        } else {
            u32 bit = 0x200;
            u16 returning = SceneActorChase_MotionFlags(actor, bit);
            u32 *flags = &actor->base.behaviorFlags;
            if (returning) {
                struct SceneActorRegistryControl *control = &group->common.control;
                if (SceneActorChase_Bits32(flags, 0x200000)) {
                    SceneActorChase_ClearWordFlags(&actor->base.statusFlags, 0x1000000);
                    SceneActorChase_ClearMotionFlagComponent(actor, bit);
                    control->mode = 0;
                    control->targetId = 0;
                    control->timer = 0;
                }
                SceneActorAttachment_ReplaceResponseSlot(actor, 0, 2, actor->base.category);
            }
            Golem_SetRouteFlags(flags, 0x10);
            actor->base.animationDurationScale = 0x40;
            SceneActorDelay_Prepare(&group->response, actor->base.onAlternateEntry, 7, 60);
            SceneActorChase_SnapToRoute(group->destination, &group->homeRoute);
            group->destination->pad = 1;
            if (!SceneActorChase_TryRoute(actor, group->route, &actor->base.body.position,
                                          group->destination))
                Callback_InvokeActor(actor, group->fallback);
        }
    } else
        actor->base.stateTimer++;
}

static inline u8 TakeFlag(u8 *flag)
{
    if (*flag) {
        *flag = 0;
        return TRUE;
    }
    return FALSE;
}

void Golem_WaitDashWindup(struct Golem *actor)
{
    struct Golem *context = actor->chase.base.context;
    struct SceneActorBody *body = &actor->chase.base.body;
    TakeFlag(&actor->chase.base.stateEntered);
    if (Golem_InvokeEnabledBehavior(&actor->chase))
        return;
    body->direction = actor->chase.base.tracking.heading;
    if ((s32)actor->chase.base.stateTimer > 0x77) {
        SceneActorChase_SetState(&actor->chase, 0, 2, GOLEM_BEHAVIOR_DASH);
        context->dashMeter = 0;
    }
    actor->chase.base.stateTimer++;
}

/* Golem_RunDash: on entry hands control to the slide state (Golem_UpdateDash, kind 0x29), faces the stored heading and sets the context push speed to 0x200; after 30 frames or once the control finishes, reports the pending context event and returns to the idle control (Golem_UpdateRollStop, kind 0x27) in phase 2/3 (provisional name) */

void Golem_UpdateDash(void);

void Golem_RunDash(struct ChaseActor *actor)
{
    struct Golem *context = actor->base.context;
    struct SceneActorBody *body = &actor->base.body;
    if (TakeFlag(&actor->base.stateEntered)) {
        SceneActorChase_SetControl(actor, Golem_UpdateDash, 0x29);
        actor->base.stepDone = 0;
        body->direction = actor->base.tracking.heading;
        context->speed = 0x200;
    }
    if ((s32)actor->base.stateTimer > 0x1E || actor->base.stepDone) {
        if (context->dashHitId) {
            actor->base.spottedObjectId = context->dashHitId;
            Callback_InvokeActor(actor, actor->base.targetQuery);
        }
        SceneActorChase_SetControl(actor, Golem_UpdateRollStop, 0x27);
        SceneActorChase_SetPhase(actor, 2, GOLEM_BEHAVIOR_END_ROLL);
    } else {
        actor->base.stateTimer++;
    }
}

void Golem_UpdateRecoil(void);

void Golem_RecoilThenRoll(struct ChaseActor *actor)
{
    struct Golem *body = actor->base.context;
    u8 busy;
    if (Chase_TakeArrived(actor)) {
        SceneActorChase_SetControl(actor, Golem_UpdateRecoil, 0x2A);
        actor->base.stepDone = 0;
        SceneActorChase_SetActorFlags(actor, 0x2000);
    }
    busy = Golem_InvokeEnabledBehavior(actor);
    if (busy)
        return;
    if (actor->base.stepDone) {
        body->rollTarget = body->targetDestination;
        Golem_AlignRollTarget(body);
        SceneActorChase_SetControl(actor, Golem_UpdateRolling, 0x23);
        SceneActorChase_SetPhase(actor, 2, GOLEM_BEHAVIOR_ROLL);
    } else
        actor->base.stateTimer++;
}

/* Golem_DashOrRecenter: builds up charge and cools the charge timer; if the target player is dazzled goes idle (kind 0x27), else charges at the partner when ready (kind 0x28); otherwise walks back to the centre of its home cell, idling there once within reach (tentative) */

/* Player slot of an actor (byte +8), or -1 when it is not a player (> 3). */

/* Charge up while the target player is not dazzled (flag 0x20000): the target is the partner's
 * player slot in co-op modes, else player 0. The charge grows faster the closer the body. */

/* Can the body charge at its partner: enough stored charge, closer than its range, in reach? */

void Golem_DashOrRecenter(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    struct Golem *body = actor->base.context;
    if (Chase_TakeArrived(actor))
        actor->base.stepDone = 0;
    if (Golem_InvokeEnabledBehavior(actor))
        return;
    if (actor->base.stepDone) {
        Golem_FillDashMeter(body);
        body->stamina -= 0x1E;
        if (Test(gEngineFlags, 0x4800)) {
            s32 index;
            if (!actor->base.tracking.target)
                goto check;
            index = SceneActorChase_PlayerSlot(actor->base.tracking.target);
            if (index < 0)
                goto check;
            if (!IsDazzled(gPlayers[index]))
                goto check;
            SceneActorChase_SetControl(actor, Golem_UpdateRollStop, 0x27);
            SceneActorChase_SetPhase(actor, 2, GOLEM_BEHAVIOR_END_ROLL);
            return;
        } else {
            if (!IsDazzled(gPlayers[0]))
                goto check;
            SceneActorChase_SetControl(actor, Golem_UpdateRollStop, 0x27);
            SceneActorChase_SetPhase(actor, 2, GOLEM_BEHAVIOR_END_ROLL);
            return;
        }
    check:
        if (body->stamina <= 0) {
            if (!Golem_CanDash(body)) {
                SceneActorChase_SetControl(actor, Golem_UpdateRollStop, 0x27);
                SceneActorChase_SetPhase(actor, 2, GOLEM_BEHAVIOR_END_ROLL);
                return;
            }
        } else if (!Golem_CanDash(body))
            goto approach;
        SceneActorChase_SetControl(actor, Golem_UpdateDashWindup, 0x28);
        SceneActorChase_SetPhase(actor, 2, GOLEM_BEHAVIOR_DASH_WINDUP);
        return;
    approach: {
        struct ContactPosition center, delta;
        SceneActorTerrain_GetCenter(actor->base.terrainCell, &center);
        Golem_CenterPositionInCell(&center);
        SceneActorTerrain_Subtract(&delta, &actor->base.body.position, &center);
        if (delta.x * delta.x + delta.z * delta.z <= 0xFFF) {
            Golem_AlignRollTarget(body);
            SceneActorChase_SetPhase(actor, 2, GOLEM_BEHAVIOR_WINDUP_THEN_ROLL);
            return;
        }
        ((struct ChaseRouteProbe *)group->route)->destination = center;
        SceneActorTerrain_Subtract(&delta, &center, &actor->base.body.position);
        {
            u8 direction = ((Math_Atan2(delta.x, delta.z) + 0x20) & 0xFF) >> 6 << 6;
            actor->base.body.direction = direction;
            body->rollHeading = direction;
        }
        SceneActorChase_SetControl(actor, Golem_UpdateRolling, 0x23);
        SceneActorChase_SetPhase(actor, 2, GOLEM_BEHAVIOR_ROLL);
    }
    } else
        actor->base.stateTimer++;
}

/* This class's own copies of the shared chase inlines it compiles differently. */

static inline s32 Golem_CellAt(struct ContactPosition *position)
{
    return SceneActorChase_CellIndex(position->x >> 8, position->z >> 8);
}

static inline u32 Golem_Height(struct ContactPosition *position)
{
    return SceneActorChase_HeightAt(Golem_CellAt(position), position);
}

static inline void Golem_SnapToRoute(struct ContactPosition *position,
                                     struct SceneActorRegistryRoute *route)
{
    position->x = route->point->x;
    position->z = route->point->z;
    position->y = Golem_Height(position);
}

void Golem_HoldWindupPose(void);

static inline void Golem_RouteAfterArrival(void *obj)
{
    struct ContactPosition target;
    struct ChaseActor *actor = obj;
    struct SceneActorChaseGroup *group = SceneActorChase_GroupOf(obj);
    struct SceneActorChaseTracking *tracking = &actor->base.tracking;
    s32 cell, player;
    const u16 *randomSamples = gRandomTable;
    void **callback;
    Golem_SnapToRoute(group->destination, &group->homeRoute);
    if (SceneActorChase_Test(gEngineFlags, 0x4800)) {
        struct SceneActorChaseTarget *t = tracking->target;
        if (!t)
            goto invalid_target;
        player = SceneActorChase_PlayerSlot(t);
        if (player < 0) {
        invalid_target:
            callback = &group->fallback;
            goto invoke;
        }
        cell = ((struct SceneActorChasePlayer *)gPlayers[player])->cell->index;
    } else {
        struct SceneActorChaseTarget *t = tracking->target;
        cell = SceneActorChase_CellIndex(t->position.x >> 8, t->position.z >> 8);
        player = 0;
    }
    if (cell != actor->base.terrainCell &&
        !SceneActorChase_Bits32(&gPlayers[player]->statusFlags, 0x20000))
        goto reroute;
    if (SceneActorChase_MotionFlags(actor, 0x400))
        return;
    SceneActorChase_ClearFlagComponent((void *)&group->common.gate.flags, 4);
    if (SceneActorChase_MotionFlags(actor, 0x80)) {
        SceneActorChase_SetControl(actor, group->common.gate.control, 0x1A);
        SceneActorChase_SetBehavior(actor, 12);
    } else {
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        SceneActorChase_SetBehavior(actor, 5);
        Golem_SnapToRoute(group->destination, &group->homeRoute);
        (group->destination)->y =
            SceneActorChase_HeightAt(Golem_CellAt(group->destination), group->destination);
        (group->destination)->pad = 0;
    }
    {
        u8 saved = actor->base.body.direction;
        SceneActorChase_BeginTurn(obj, saved, randomSamples);
    }
    SceneActorTerrain_RequestRetreatRoute(obj);
    actor->base.animationDurationScale = 0x20;
    return;
reroute:
    SceneActorTerrain_GetCenter(cell, &target);
    if (SceneActorChase_TryRoute(obj, group->route, &actor->base.body.position, &target))
        return;
    callback = &group->fallback;
invoke:
    Callback_InvokeActor(actor, *callback);
}

/* Resume the saved response, then select the arrival or reroute operation. */

void Golem_ArriveAndRestore(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    if (SceneActorControl_TakeStateEntry(actor)) {
        SceneActorChase_SetControl(actor, Golem_HoldWindupPose, 0x2C);
        actor->base.stepDone = 0;
    }
    if (!actor->base.stepDone)
        return;
    SceneActorAnimation_SelectDirectionalEntry(&actor->base, GOLEM_ANIMATION_STAND);
    SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAfterDelay, 14);
    if (SceneActorChase_MotionFlags(actor, 0x80))
        SceneActorDelay_Prepare(&group->response, group->common.gate.control, 12, 120);
    else
        SceneActorDelay_Prepare(&group->response, actor->base.onAlternateEntry, 7, 120);
    SceneActorChase_SetActorFlags(actor, 0x10);
    actor->base.animationDurationScale = 0x20;
    SceneActorChase_SetState(actor, 3, 1, 0);
    Golem_RouteAfterArrival(actor);
}

static void *sGolemBehaviorHandlers[] = {
    Golem_BeginRoll,         Golem_Roll,
    Golem_DashOrRoll,   Golem_EndRoll,
    Golem_WaitDashWindup,    Golem_RunDash,
    Golem_WindUpThenRoll, Golem_DashOrRecenter,
    Golem_RecoilThenRoll,       Golem_ArriveAndRestore,
};

void Golem_InitSpecialActionHandlers(struct Golem *actor)
{
    actor->chase.base.behaviorCallbacks = sGolemBehaviorHandlers;
}

void Golem_TickFacingQuadrant(void *);

s32 Callback_InvokeActor(void *, void *);

void SceneActorControl_DispatchControl(void *);

void Golem_UpdateEffectsAndContacts(void *);

s32 Golem_OnUpdate(struct ChaseActor *actor)
{
    u32 mask;
    Golem_TickFacingQuadrant(actor);
    mask = 0x2000;
    if ((actor->base.motionFlags & mask) || actor->base.hitLockTimer == 0) {
        Callback_InvokeActor(actor, actor->base.stateCallbacks[actor->base.state]);
        SceneActorControl_DispatchControl(actor);
    }
    Golem_UpdateEffectsAndContacts(actor);
    return 1;
}

void SceneActor_UpdateBehaviorCallbacks(void *);

s32 Golem_OnSharedActorUpdate(void *actor)
{
    SceneActor_UpdateBehaviorCallbacks(actor);
    return 0;
}

void SceneActorEffects_ReleaseResources(void *);

s32 Golem_OnDestroy(u8 *actor)
{
    SceneActorEffects_ReleaseResources(actor);
    return 0;
}

void *Heap_Alloc(s32 size); /* first-fit allocation from gHeapHead; NULL on failure */

void Memory_Clear(void *dst, s32 bytes); /* zero fill (bytes, then CpuSet words) */

void SceneActorRegistry_SetObjectContext(void *, void *, s32, s32);


u32 SceneActorReaction_OnEnemyDefault(void);

void SceneActorReaction_ResolvePlacementDamage(void);

void SceneActorScript_OnCommand(void *actor, const u16 *command);

u32 Route_GetCurrentPointFacing(void *);

void AnimData_SelectPaletteBank(void *, s32);

void SceneActorPlacement_HideActor(void *, s32);

void SceneActorAnimation_SelectDirectionalEntry(struct RoomActor *, s32);

s32 Anim_Step(void *, void *);

void SceneActorBehavior_InstallCallbackTables(void *);

void SceneActorTerrain_ReadScriptParameters(void *);

u8 SceneActorRegistry_LinkActor(void *);

void SceneActorBehavior_InitializeShadow(void *);

void SceneActorMovement_ResolveRoutePosition(void *);

u8 SceneActorTarget_UpdateTrackedContact(void *);

void SceneActorPlacement_ResetStateThree(void);

void SceneActorReaction_BeginTargetRecovery(void);

static inline void GolemInit_ResetFlags(void *object)
{
    struct Golem *actor = object;
    actor->golemFlags = 0;
}

static inline void GolemInit_InitializeBody(void *object, u32 *fill)
{
    struct Golem *golem = object;
    struct SceneActorChaseGroup *group = &golem->chase.group;
    struct SceneActorBody *body = &golem->chase.base.body;
    struct ContactPosition origin;
    s32 mode, secondLimit, firstLimit, gateDuration, identity;
    struct SceneActorRegistryRoute *rt;
    golem->chase.base.behaviorFlags = 0;
    golem->chase.base.statusFlags = 0;
    golem->chase.base.enabled = 0;
    golem->chase.base.bounceTenths = 8;
    golem->chase.base.placementFlags = MonsterInit_ReadKeywordHalfword('M', 0);
    golem->chase.base.animationDurationScale = 0x40;
    MonsterInit_ClearPosition(fill, &origin);
    mode = Script_GetKeywordValue(0x4E, 0);

    MonsterInit_ReadAttacks(&golem->chase);

    if (Script_SeekToKeyword(0x6C)) {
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
    MonsterInit_ReadTargeting(&golem->chase.base.tracking);
    if (Script_GetKeywordValue(0x62, 0))
        MonsterInit_SetStatusFlags(&golem->chase, 0x200);
    golem->chase.base.findScript = MonsterInit_ReadKeywordHalfword(0x46, 0);
    golem->chase.base.scriptId = MonsterInit_ReadKeywordHalfword(0x52, 0);

    if (Script_SeekToKeyword(0x41)) {
        MonsterInit_SetInitialHealth(&golem->chase, MonsterInit_ReadHalfword(0));
        group->halfHealth = MonsterInit_Half(MonsterInit_GetInitialHealth(&golem->chase));
        golem->chase.base.bodyPower = MonsterInit_ReadByte(0);
        golem->chase.base.defense = MonsterInit_ReadByte(0);
        golem->chase.base.contactReward = MonsterInit_ReadByte(0);
        golem->chase.base.bodyAttributes = MonsterInit_ReadHalfword(0);
        golem->chase.base.bodyWeakness = MonsterInit_ReadHalfword(0);
    }

    MonsterInit_InitializeHealth(&golem->chase, MonsterInit_GetInitialHealth(&golem->chase),
                                 firstLimit, secondLimit);

    if (Script_SeekToKeyword(0x58)) {
        golem->chase.base.experience = MonsterInit_ReadWord(0);
        golem->chase.base.fieldA1 = MonsterInit_ReadByte(0);
    }
    golem->chase.base.hudKind = MonsterInit_ReadKeywordHalfword('K', 2);
    identity = (s16)Script_GetKeywordValue(0x56, -1);
    if (identity < 0)
        identity = 0xFFFF;
    golem->chase.base.hudLabel = identity;
    if (Script_GetKeywordValue(0x48, 0))
        MonsterInit_SetStatusFlags(&golem->chase, 0x800);
    if (Script_GetKeywordValue(0x4C, 0))
        MonsterInit_SetStatusFlags(&golem->chase, 0x8000);

    SceneBody_Init(body, mode, &origin, 0, 4, golem);
    rt = &group->homeRoute;
    if (MonsterInit_ReadRoute(&golem->chase, group, rt)) {
        MonsterInit_SnapToRoute(&golem->chase.base.body.position, rt);
        MonsterInit_DrawablePosition(&golem->chase);
        golem->chase.base.body.direction = Route_GetCurrentPointFacing(rt);
    }

    if (MonsterInit_TestMotionFlags(&golem->chase, 0x200))
        TargetRegistry_RegisterActor(&group->common.motionTarget, body,
                                     SceneActorReaction_SetMotionMode);
    SceneBody_SetSprite(
        body, MonsterInit_GetDrawableKind(&golem->chase) == 0 ? golem->chase.base.drawable : 0);
    if (MonsterInit_GetCategory(golem) == 0x15)
        SceneBody_SetMovementProbe(body, golem->chase.base.movementProbe, 0x3C, 0x3C);
    else
        SceneBody_SetMovementProbe(body, golem->chase.base.movementProbe, 0x40, 0x40);

    group->common.bodyId = golem->chase.base.body.id;
    group->common.bodyPosition = &golem->chase.base.body.position;
}

void Golem_InitAnimationProfile(struct RoomActor *);

void Golem_InitColliders(void *);

void Golem_InitActionHandlers(void *);

void Golem_InitSpecialActionHandlers(struct Golem *actor);

s32 Golem_OnUpdate(struct ChaseActor *actor);

u16 Golem_GetAnimationSound(void *);

void Golem_TurnTowardRouteFacing(void *);

void Golem_UpdateIdleState(void *);

void Golem_UpdateIdle(void *);

void Golem_ResumeBehaviorAfterDisplacement(void *);

void Golem_UpdateDefeat(void *);

void Golem_UpdateRevivalReturn(void *);

void SceneActorTarget_ResolvePendingObject(void);

void Golem_UpdateDying(void);

void Golem_ResumeSavedTarget(void);

void Golem_OnUnusedState(void);

void Golem_ResetCombatState(void);

void Golem_RefreshMotionRoute(void);

u8 Golem_UpdateHitReaction(void *);

void Golem_ClearControlFlag(void);

void Golem_RestoreRoute(void);

s32 Golem_OnSharedActorUpdate(void *);

s32 Golem_OnDestroy(u8 *);

static inline void GolemInit_EnableInitialFlags(struct Golem *actor)
{
    MonsterInit_SetTargetingFlags(&actor->chase.base.tracking, 1);
    MonsterInit_SetBehaviorFlags(&actor->chase, 0x1600000);
    MonsterInit_SetStatusFlags(&actor->chase, 0x8000008);
}

static inline struct Golem *GolemInit_Context(struct Golem *actor)
{
    return actor->chase.base.context;
}

static inline void GolemInit_InitializeReceiver(struct Golem *actor)
{
    MonsterInit_ClearReceiver(&actor->chase);
    GolemInit_Context(actor)->initialRange = actor->chase.base.tracking.range;
}

static inline void GolemInit_InstallCompletionCallbacks(struct Golem *golem)
{
    golem->chase.base.onMessage = SceneActorScript_OnCommand;
    golem->chase.base.update = (SceneActorResultCallback)Golem_OnSharedActorUpdate;
    golem->chase.base.destroy = (SceneActorResultCallback)Golem_OnDestroy;
}

static inline void GolemInit_InitializePaletteRange(struct Golem *actor, u32 alternate, u32 current)
{
    actor->chase.base.alternatePalette = MonsterInit_GetPaletteBase(&actor->chase) + alternate;
    actor->chase.base.paletteBank = MonsterInit_GetPaletteBase(&actor->chase) + current;
}

s32 Golem_Init(void *object)
{
    struct Golem *arg0 = object;
    struct Golem *actor = object;
    struct SceneActorChaseGroup *group = &arg0->chase.group;
    // concession-ok(const-local): CpuSet reads this fixed source word for both 8-byte fills.
    u32 zero;
    struct ContactPosition widgetPosition;
    u32 flag;

    GolemInit_ResetFlags(arg0);
    SceneActorRegistry_SetObjectContext(actor, actor, 0, 1);
    MonsterInit_SetCategory(actor, MONSTER_CATEGORY_GOLEM);
    Golem_InitAnimationProfile(&actor->chase.base);
    if (MonsterInit_GetDrawableKind(&actor->chase) == 0) {
        u8 *heap;
        actor->chase.base.drawable = Heap_Alloc(0x5C);
        Memory_Clear(actor->chase.base.drawable, 0x5C);
        heap = MonsterInit_Drawable(&actor->chase);
        MonsterInit_InitializeSprite(heap, 0x5290, 0x1E38);
        if (MonsterInit_GetCategory(actor) == 0x11 || MonsterInit_GetCategory(actor) == 0x17)
            heap[7] = 1;
        actor->chase.base.body.direction = 0;
    } else {
        u8 *heap;
        actor->chase.base.drawable = Heap_Alloc(0x80);
        Memory_Clear(actor->chase.base.drawable, 0x80);
        heap = MonsterInit_Drawable(&actor->chase);
        MonsterInit_ClearPosition(&zero, &widgetPosition);
        MonsterInit_InitializeWidget(heap, 0xCB05, 0x5290, &widgetPosition);
        actor->chase.base.animationIndex = 0xFF;
    }
    GolemInit_InitializeBody(arg0, &zero);
    MonsterInit_ReadPalette(&actor->chase, 0x27D, 0x192);
    GolemInit_InitializePaletteRange(actor, 2, 0);
    Golem_InitColliders(actor);
    MonsterInit_InstallSequenceCallbacks(
        &actor->chase, Golem_OnUpdate, Golem_GetAnimationSound, Golem_TurnTowardRouteFacing,
        Golem_UpdateIdleState, Golem_UpdateIdle, Golem_UpdateRevivalReturn,
        Golem_ResumeBehaviorAfterDisplacement, Golem_UpdateDefeat,
        SceneActorReaction_OnEnemyDefault, SceneActorTarget_UpdateTrackedContact,
        SceneActorTarget_ResolvePendingObject, SceneActorReaction_ResolvePlacementDamage,
        SceneActorPlacement_ResetStateThree);
    MonsterInit_InitializeGroupWithBounds(
        group, &arg0->routeProbe, &arg0->destination, Golem_UpdateDying, Golem_ResumeSavedTarget,
        SceneActorReaction_BeginTargetRecovery, Golem_OnUnusedState, 1, &actor->chase.base.body);
    SceneActorMovement_ResolveRoutePosition(actor);
    MonsterInit_SetRouteReset(&actor->chase, Golem_ResetCombatState);
    MonsterInit_SetReactionGate(&actor->chase, Golem_RefreshMotionRoute);
    MonsterInit_SetContactCallback(&actor->chase, Golem_UpdateHitReaction);
    group->responseCallback = Golem_ClearControlFlag;
    group->routeRestoreCallback = Golem_RestoreRoute;
    actor->chase.base.bounceTenths = 0;
    GolemInit_EnableInitialFlags(actor);
    MonsterInit_MaskColliderFlags(&actor->chase.base.colliderA, ~1);
    SceneActorBehavior_InitializeShadow(actor);
    SceneActorTerrain_ReadScriptParameters(actor);
    MonsterInit_ReadInitialMode(&actor->chase);
    flag = 0;
    if (MonsterInit_TestMotionFlags(&actor->chase, 4)) {
        MonsterInit_SetStatusFlags(&actor->chase, 0x2000);
        flag = 1;
    }
    if (flag != 1) {
        MonsterInit_SetState(&actor->chase, 0, 0, 0);
        SceneActorChase_SetControl(&actor->chase, MonsterInit_GetStandingControl(&actor->chase), 0);
    }
    MonsterInit_InitializeRegion(&actor->chase);
    if (MonsterInit_TestMotionFlags(&actor->chase, 0x40))
        MonsterInit_MaskColliderFlags(&actor->chase.base.colliderA, ~0x100);
    if (Script_GetKeywordValue(0x53, 0) || !MonsterInit_IsInCurrentRegion(&actor->chase))
        SceneActorPlacement_HideActor(actor, 0);
    SceneActorAnimation_SelectDirectionalEntry(actor, GOLEM_ANIMATION_STAND);
    if (MonsterInit_GetDrawableKind(&actor->chase) == 0)
        DisplaySequence_Step(actor->chase.base.drawable);
    else
        Anim_Step(actor->chase.base.drawable + 0x20, actor->chase.base.drawable);
    GolemInit_InitializeReceiver(actor);
    SceneActorBehavior_InstallCallbackTables(actor);
    Golem_InitActionHandlers(actor);
    Golem_InitSpecialActionHandlers(actor);

    arg0->stopPhase = 0;
    arg0->stamina = 0x78;
    arg0->pursuitFrames = 0;
    arg0->settleSpeed = 2;
    arg0->speed = 0;
    arg0->stamina = 0xA0;
    arg0->windupFrames = 0;
    arg0->responseCount = 0;
    arg0->field693 = 0;

    MonsterInit_SaveControl(MonsterInit_SavedControlOf(&actor->chase), &actor->chase);
    GolemInit_InstallCompletionCallbacks(actor);
    if (!SceneActorRegistry_LinkActor(actor))
        return -1;
    return 0;
}

s32 Golem_Init(void *object);

void Heap_Free(void *);

void Golem_Create(void)
{
    struct Golem *p = Heap_Alloc(sizeof(*p));
    if (p != 0) {
        Memory_Clear(p, sizeof(*p));
        if (Golem_Init(p) < 0) {
            Golem_OnDestroy((void *)p);
            Heap_Free(p);
        }
    }
}
