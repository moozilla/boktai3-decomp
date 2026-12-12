#include "global.h"
#include "player/player.h"
#include "scene/motion/scene_actor_chase_reaction.h"
#include "scene/motion/scene_actor_gate.h"
#include "scene/actor/scene_actor_reaction.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "scene/motion/scene_actor_terrain.h"
#include "scene/actor/animation_apply.h"
#include "scene/collision/scene_actor_delayed_response.h"

void SceneActorReaction_PlayAnimationBUntilComplete(void);

void SceneActorAttachment_ReplaceResponseSlot(void *, u32, u32, u32);

void SceneActorBehavior_CallActionScript(struct RoomActor *actor);

static inline void Skeleton_SnapDelayedRoute(struct ContactPosition *position,
                                             struct SceneActorRegistryRoute *route)
{
    position->x = route->point->x;
    position->z = route->point->z;
    position->y = SceneActorTerrain_GetHeight(SceneActorChase_CellAt(position), position);
}

static inline void Skeleton_BeginDelayedTurn(void *obj, u32 saved, const u16 *randomSamples)
{
    struct ChaseActor *actor = obj;
    struct SceneActorChaseGroup *group = SceneActorChase_GroupOf(actor);

    if (!SceneActorChase_MotionFlags(actor, 0x400) &&
        !SceneActorChase_TestField((u16 *)&group->common.gate.flags, SCENE_ACTOR_GATE_PENDING)) {
        group->turn.direction =
            SceneActorChase_RandomDirectionExcept(actor->base.body.direction, randomSamples);
        {
            struct SceneActorChaseSavedControl *savedControl = &group->saved;
            savedControl->control = actor->base.target;
            savedControl->kind = actor->base.controlKind;
            savedControl->state = actor->base.state2A8;
            savedControl->phase = actor->base.phase2A9;
            savedControl->behavior = actor->base.behavior2AA;
        }
        group->turn.savedDirection = saved;
        SceneActorChase_SetControl(actor, group->turnControl, 0x1B);
        SceneActorChase_SetState(actor, 3, 1, 0);
        group->turn.turnsRemaining = 6;
    }
}

/* Resume the tracked route, or invoke the group fallback if rerouting fails. */
static inline void Skeleton_ArriveAfterDelay(void *obj)
{
    struct ContactPosition target;
    struct ChaseActor *actor = obj;
    struct SceneActorChaseGroup *group = SceneActorChase_GroupOf(actor);
    struct SceneActorChaseTracking *tracking = &actor->base.tracking;
    s32 cell, player;
    const u16 *randomSamples = gRandomTable;

    Skeleton_SnapDelayedRoute(group->destination, &group->homeRoute);
    if (SceneActorChase_Test(gEngineFlags, 0x4800)) {
        struct SceneActorChaseTarget *t = tracking->target;
        if (!t)
            goto fallback;
        player = SceneActorChase_PlayerSlot(t);
        if (player < 0)
            goto fallback;
        cell = ((struct SceneActorChasePlayer *)gPlayers[player])->cell->index;
    } else {
        struct SceneActorChaseTarget *t = tracking->target;
        cell = SceneActorTerrain_GetCellIndex(&t->position);
        player = 0;
    }
    if (cell == actor->base.terrainCell ||
        SceneActorChase_Bits32(&gPlayers[player]->statusFlags, 0x20000)) {
        if (SceneActorChase_MotionFlags(actor, 0x400))
            return;
        SceneActorChase_GroupClearFlags(group, SCENE_ACTOR_GATE_PENDING);
        if (SceneActorChase_MotionFlags(actor, SCENE_ACTOR_MOTION_GATE_CONTROL)) {
            SceneActorChase_SetControl(actor, group->common.gate.control, 0x1A);
            SceneActorChase_SetState(actor, 0, 0, 12);
        } else {
            SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
            SceneActorChase_SetState(actor, 0, 0, 5);
            Skeleton_SnapDelayedRoute(group->destination, &group->homeRoute);
            group->destination->y = SceneActorTerrain_GetHeight(
                SceneActorTerrain_GetCellIndex(group->destination), group->destination);
            group->destination->pad = 0;
        }
        Skeleton_BeginDelayedTurn(obj, actor->base.body.direction, randomSamples);
        SceneActorTerrain_RequestRetreatRoute(obj);
        actor->base.field2C2 = 0x20;
        return;
    }
    SceneActorTerrain_GetCenter(cell, &target);
    if (SceneActorChase_TryRoute(obj, group->route, &actor->base.body.position, &target))
        return;
fallback:
    Callback_InvokeActor(actor, group->fallback);
}

/* The rise uses the facing and flags of profile entry zero but has a category-specific frame. */
static inline struct SceneActorProfileEntry *Skeleton_RiseProfile(struct RoomActor *actor,
                                                                  u8 *variant, u8 *mirror)
{
    SceneActorAnimation_GetDirectionFrame(actor, variant, mirror);
    return SceneActorProfiles_GetEntryAddress(actor->profileId, actor->profileMode, 0);
}

/* Recover from the directional rise, then resume or redirect the route. */
void Skeleton_UpdateRiseRecovery(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;

    if (SceneActorControl_TakeStateEntry(actor)) {
        actor->base.body.direction = actor->base.tracking.heading;
        if (actor->base.category == MONSTER_CATEGORY_SKELETON) {
            if (SceneActorChase_MotionFlags(actor, 0x200) || actor->base.animationIndex == 0x63) {
                u8 variant, mirror;
                struct SceneActorProfileEntry *entry =
                    Skeleton_RiseProfile(&actor->base, &variant, &mirror);
                SceneActorAnimation_Apply(&actor->base, 0x63, variant, mirror | entry->flags);
                actor->base.stepDone = 1;
            } else
                SceneActorChase_SetControl(actor, SceneActorReaction_PlayAnimationBUntilComplete,
                                           10);
        } else if (actor->base.category == MONSTER_CATEGORY_SKELETON_GUARD) {
            if (SceneActorChase_MotionFlags(actor, 0x200) || actor->base.animationIndex == 0x65) {
                u8 variant, mirror;
                struct SceneActorProfileEntry *entry =
                    Skeleton_RiseProfile(&actor->base, &variant, &mirror);
                SceneActorAnimation_Apply(&actor->base, 0x65, variant, mirror | entry->flags);
                actor->base.stepDone = 1;
            } else
                SceneActorChase_SetControl(actor, SceneActorReaction_PlayAnimationBUntilComplete,
                                           10);
        } else if (actor->base.category == MONSTER_CATEGORY_SKELETON_ARMED) {
            if (SceneActorChase_MotionFlags(actor, 0x200) || actor->base.animationIndex == 0x67) {
                u8 variant, mirror;
                struct SceneActorProfileEntry *entry =
                    Skeleton_RiseProfile(&actor->base, &variant, &mirror);
                SceneActorAnimation_Apply(&actor->base, 0x67, variant, mirror | entry->flags);
                actor->base.stepDone = 1;
            } else
                SceneActorChase_SetControl(actor, SceneActorReaction_PlayAnimationBUntilComplete,
                                           10);
        }
        SceneActorAttachment_ReplaceResponseSlot(actor, 0, 0, actor->base.category);
        SceneActorBehavior_CallActionScript(&actor->base);
        SceneActorChase_ArmGate(actor);
    }
    if (actor->base.stepDone) {
        SceneActorChase_SelectState(actor, 0, 0, 12);
        SceneActorChase_ResetStateEntry(actor);
        SceneActorChase_SetControl(actor, group->common.gate.control, 0x1A);
        Skeleton_ArriveAfterDelay(actor);
    } else
        actor->base.counter2AC++;
}

u8 SceneActorReaction_BeginContactResponse(void *);

static inline void
Skeleton_SnapDelayedRoute_UpdateDelayedArrival(struct ContactPosition *position,
                                               struct SceneActorRegistryRoute *route)
{
    position->x = route->point->x;
    position->z = route->point->z;
    position->y = SceneActorChase_HeightAt(SceneActorChase_CellAt(position), position);
}

static inline void Skeleton_BeginDelayedTurn_UpdateDelayedArrival(void *obj, u32 saved,
                                                                  const u16 *randomSamples)
{
    struct ChaseActor *actor = obj;
    struct SceneActorChaseGroup *group = &actor->group;
    if (!SceneActorChase_MotionFlags(actor, 0x400) &&
        !SceneActorChase_TestField((u16 *)&group->common.gate.flags, 4)) {
        group->turn.direction =
            SceneActorChase_RandomDirectionExcept(actor->base.body.direction, randomSamples);
        SceneActorChase_SaveControl(&group->saved, actor);
        group->turn.savedDirection = saved;
        SceneActorChase_SetControl(actor, group->turnControl, 0x1B);
        SceneActorChase_SetState(actor, 3, 1, 0);
        group->turn.turnsRemaining = 6;
    }
}

/* A successful cell-center reroute returns one. Other paths leave the
 * caller to try the separate partner-position route. */

static inline u8 Skeleton_ArriveAfterDelay_UpdateDelayedArrival(void *obj)
{
    struct ContactPosition target;
    struct ChaseActor *actor = obj;
    struct SceneActorChaseGroup *group = &actor->group;
    struct SceneActorChaseTracking *tracking = &actor->base.tracking;
    s32 cell, player;
    const u16 *randomSamples = gRandomTable;
    void **callback;
    Skeleton_SnapDelayedRoute_UpdateDelayedArrival(group->destination, &group->homeRoute);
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
        cell = SceneActorChase_CellAt(&t->position);
        player = 0;
    }
    if (cell != actor->base.terrainCell &&
        !SceneActorChase_Bits32(&gPlayers[player]->statusFlags, 0x20000))
        goto reroute;
    if (SceneActorChase_MotionFlags(actor, 0x400))
        return 0;
    {
        u32 bits = 4;
        group->common.gate.flags &= ~bits;
    }
    if (SceneActorChase_MotionFlags(actor, 0x80)) {
        SceneActorChase_SetControl(actor, group->common.gate.control, 0x1A);
        SceneActorChase_SetBehavior(actor, 12);
    } else {
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        SceneActorChase_SetBehavior(actor, 5);
        Skeleton_SnapDelayedRoute_UpdateDelayedArrival(group->destination, &group->homeRoute);
        group->destination->y = SceneActorChase_HeightAt(SceneActorChase_CellAt(group->destination),
                                                         group->destination);
        group->destination->pad = 0;
    }
    Skeleton_BeginDelayedTurn_UpdateDelayedArrival(obj, actor->base.body.direction, randomSamples);
    SceneActorTerrain_RequestRetreatRoute(obj);
    actor->base.field2C2 = 0x20;
    return 0;
reroute:
    SceneActorChase_CellCenter(cell, &target);
    if (SceneActorChase_TryRoute(obj, group->route, &actor->base.body.position, &target))
        return 1;
    callback = &group->fallback;
invoke:
    Callback_InvokeActor(actor, *callback);
    return 0;
}

void Skeleton_UpdateDelayedArrival(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    if (SceneActorControl_TakeStateEntry(actor))
        actor->base.body.direction = actor->base.tracking.heading;
    if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque))
        return;
    if (SceneActorReaction_BeginContactResponse(actor))
        return;
    if ((s32)actor->base.counter2AC > 60) {
        if (SceneActorChase_QueryMotionFlags(actor, 0x80)) {
            SceneActorChase_SetState(actor, 0, 0, 12);
            SceneActorChase_SetControl(actor, group->common.gate.control, 0x1A);
            Skeleton_ArriveAfterDelay_UpdateDelayedArrival(actor);
        } else {
            SceneActorChase_SetState(actor, 3, 1, 0);
            SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAfterDelay, 14);
            SceneActorAttachment_ReplaceResponseSlot(actor, 0, 2, actor->base.category);
            SceneActorDelay_Prepare((void *)&group->saved, actor->base.onAlternateEntry, 7, 30);
            Skeleton_SnapDelayedRoute_UpdateDelayedArrival(group->destination, &group->homeRoute);
            if (!SceneActorChase_TryRoute(actor, group->route, &actor->base.body.position,
                                          group->destination)) {
                SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0);
                SceneActorChase_SetState(actor, 3, 0, 0);
            } else {
                group->destination->pad = 1;
            }
        }
    } else
        actor->base.counter2AC++;
}

static void *sSkeletonAltBehaviorHandlers[] = {
    Skeleton_UpdateRiseRecovery,
    Skeleton_UpdateDelayedArrival,
};

void Skeleton_SetAttackControlTable(void *object)
{
    struct ChaseActor *actor = object;
    actor->base.alternateBehaviorCallbacks = (void **)sSkeletonAltBehaviorHandlers;
}
