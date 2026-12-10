#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/collision/scene_actor_delayed_response.h"
#include "monsters/mimic.h"
#include "engine/math/math_shift.h"
#include "scene/actor/scene_actor_visibility.h"
#include "scene/motion/scene_actor_turn.h"
#include "scene/motion/scene_actor_terrain.h"
#include "engine/math/movement_curve.h"
#include "monsters/dog.h"

static inline void SaveControl(struct SceneActorDelayedResponse *packet, void *control, u8 behavior)
{
    packet->delay = 30;
    packet->control = control;
    packet->state = 0;
    packet->phase = 0;
    packet->behavior = behavior;
}

static inline void clearRouteFlag(u32 *flags)
{
    u32 mask = ~0x1000000;
    *flags &= mask;
}

static inline void *UpdateCallback(struct ChaseActor *actor)
{
    return actor->base.contactQuery.opaque;
}

static inline u8 Mimic_FinishRoute(struct ChaseActor *actor, s32 result, void *route,
                                   struct ContactPosition *position, struct ContactPosition *target)
{
    if (!result) {
        MimicChase_ClearBits(&actor->base.motionFlags, 0x200);
        return 0;
    }
    result = Terrain_ApplyBlocked(route, position, target);
    if (result) {
        if (result != 2)
            Memory_Clear(&actor->base.body.motion, 8);
        return 1;
    }
    MimicChase_ClearBits(&actor->base.motionFlags, 0x200);
    return 0;
}

static inline void Mimic_SaveRouteControl(struct ChaseActor *actor, struct Mimic *context,
                                          struct SceneActorChaseGroup *group, u32 *flags)
{
    u8 outside = SceneActorAttachment_TestPositionWindow((void *)actor, &context->origin, 32, 32);
    if (!outside) {
        SceneActorChase_AndWordFlags(flags, ~0xc0);
        SaveControl((struct SceneActorDelayedResponse *)&group->saved, actor->base.onAlternateEntry,
                    2);
    } else {
        SceneActorChase_AndWordFlags(flags, ~0xC0);
        SaveControl((struct SceneActorDelayedResponse *)&group->saved, actor->base.onStanding, 0);
        SceneActorChase_ClearBits(&context->reactionFlags, 1);
    }
    actor->base.field2C2 = 0x40;
}

// confidence=low: provisional name; recovery after a hit (state 3 -> delayed restore), Mimic-owned.

void Mimic_UpdateHitRecovery(struct ChaseActor *actor)
{
    struct Mimic *context = actor->base.context;
    if (SceneActorControl_TakeStateEntry(actor)) {
        struct SceneActorChaseTracking *motion;
        struct SceneActorRegistryControl *control;
        u16 *flags;
        motion = &actor->base.tracking;
        motion->target = NULL;
        actor->base.field2C2 = 0x40;
        actor->group.common.gate.flags = 0;
        actor->group.common.gate.counter = 0;
        flags = &actor->base.motionFlags;
        {
            u32 mask = ~0x380;
            mask &= *flags;
            *flags = mask;
        }
        {
            s32 mask = ~0x18;
            mask &= motion->flags;
            motion->flags = mask;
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
    }
    if ((s32)actor->base.counter2AC > 30) {
        struct SceneActorChaseGroup *group = &actor->group;
        SceneActorChase_AndWordFlags(&actor->base.behaviorFlags, ~0x100);
        {
            struct Mimic *current = actor->base.context;
            u16 mask = 1;
            struct SceneActorReactionMotionFlags *mode = (void *)&current->reactionFlags;
            mode->bits |= mask;
        }
        SceneActorAttachment_ReplaceResponseSlot(actor, 0, 2, actor->base.category);
        SceneActorTerrain_EnterState(actor, 3, 1, 0);
        SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAfterDelay, 14);
        {
            void *route = actor->group.route;
            struct ContactPosition *position = &actor->base.body.position;
            s32 result = Nav_IsPositionInMesh(route, position, &context->origin);
            u32 *savedFlags = &actor->base.behaviorFlags;
            if (Mimic_FinishRoute(actor, result, route, position, &context->origin))
                Mimic_SaveRouteControl(actor, context, group, savedFlags);
        }
    } else {
        Callback_InvokeActor(actor, UpdateCallback(actor));
        actor->base.counter2AC++;
    }
}
void Mimic_ResetIdleControl(struct ChaseActor *);
void SceneActorRoute_UpdateTriggeredWaitPhase(struct ChaseActor *);
void SceneActor_UpdateAlternateEntryPhase(struct ChaseActor *);
void SceneActorRoute_UpdateTimedPhase(struct ChaseActor *);
void SceneActorRoute_UpdateContactRecovery(struct ChaseActor *);
void SceneActorRoute_UpdateReturnEntry(struct ChaseActor *);
void SceneActorRoute_UpdateRouteCompletion(struct ChaseActor *);
void SceneActorRoute_UpdateDelayedEntry(struct ChaseActor *);
void SceneActorControl_UpdateContactWait(struct ChaseActor *);
void Mimic_UpdateLeapControl(struct ChaseActor *);
void Mimic_UpdateShadowlessApproach(struct ChaseActor *);
void SceneActor_StartFlaggedAnimationPhase(struct Dog *);
static void *sMimicActionHandlers[] = {
    Mimic_ResetIdleControl,
    SceneActorRoute_UpdateTriggeredWaitPhase,
    SceneActor_UpdateAlternateEntryPhase,
    SceneActorRoute_UpdateTimedPhase,
    NULL,
    SceneActorRoute_UpdateContactRecovery,
    SceneActorRoute_UpdateReturnEntry,
    SceneActorRoute_UpdateRouteCompletion,
    Mimic_UpdateHitRecovery,
    SceneActorRoute_UpdateDelayedEntry,
    SceneActorControl_UpdateContactWait,
    NULL,
    NULL,
    NULL,
    NULL,
    Mimic_UpdateLeapControl,
    Mimic_UpdateShadowlessApproach,
    SceneActor_StartFlaggedAnimationPhase,
};

void Mimic_InitBehaviorTable(struct ChaseActor *actor)
{
    actor->base.callbacks284 = sMimicActionHandlers;
}

s32 Mimic_UpdateReactionState(struct ChaseActor *actor)
{
    Mimic_ResetExpiredTarget(actor);
    return 1;
}

/* SceneActor_EnterFlaggedEntryPhase: plays directional entry 16 once, clears the 0x4 bit, and forwards the restart flag */

void SceneActor_EnterFlaggedEntryPhase(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.field2B2)) {
        SceneActorAnimation_SelectEntryFlags(
            &actor->base, 16, SceneActor_GetDirectionFlags(actor->base.body.direction));
        {
            struct ContactCollider *collider = &actor->base.colliderB;

            collider->flags &= ~4;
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

static inline u8 HasMode(struct Mimic *p)
{
    u32 mask = 1;
    if (p->reactionFlags & mask)
        return 1;
    return 0;
}

// confidence=low: generic scene actor leap; species ownership is not established.

void SceneActor_LeapTowardTarget(struct ChaseActor *actor)
{
    struct Mimic *context = actor->base.context;
    struct SceneActorChaseGroup *group = &actor->group;
    struct ContactPosition point, delta;
    const u16 *samples = gRandomTable;
    if (SceneActorControl_TakeFlag(&actor->base.field2B2)) {
        s32 correcting;
        s32 speed;
        if (!HasMode(context)) {
            if (!Mimic_TryTargetRoute(actor->base.context)) {
                SceneActor_ResetCollisionReaction(actor);
                return;
            }
        } else if (!Mimic_TryPursuitRoute(actor->base.context))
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
                s32 base = context->leapSpeed - 2;
                speed = base + (random & 3);
            }
        }
        actor->base.body.direction = Math_Atan2(delta.x, delta.z);
        Polar(&actor->base.secondaryMotion, actor->base.body.direction, speed);
        actor->base.secondaryMotion.y = 24;
        SceneActorAnimation_SelectEntryFlags(
            (void *)actor, 14, SceneActor_GetDirectionFlags(actor->base.body.direction));
        Sound_PlaySong(0x1B2);
        ActorShadow_Enable(actor->base.shadow);
    } else {
        u32 mask = 16;
        if (actor->base.statusFlags & mask)
            actor->base.stepDone = 1;
    }
}

void SceneActor_EnterShadowlessPhase(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.field2B2)) {
        if (SceneActor_IsCollisionTargetUnavailable(&actor->base)) {
            SceneActorAnimation_SelectEntryFlags(
                &actor->base, 15, SceneActor_GetDirectionFlags(actor->base.body.direction));
        } else {
            SceneActorAnimation_SelectEntryFlags(
                &actor->base, 16, SceneActor_GetDirectionFlags(actor->base.body.direction));
        }
        ActorShadow_Disable(actor->base.shadow);
    }
    if (actor->base.restart)
        actor->base.stepDone = 1;
}

void SceneActor_RestoreSavedTargetOnCompletion(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.field2B2)) {
        struct ContactCollider *collider;
        SceneActorAnimation_SelectEntryFlags(
            actor, 0, SceneActor_GetDirectionFlags(actor->base.body.direction));
        (&actor->base.colliderA)->flags |= 4;
    }
    {
        u32 mask = 0x10;
        if (actor->base.statusFlags & mask) {
            struct ContactCollider *collider;
            (&actor->base.colliderA)->flags &= 0xFFFB;
            SceneActorChase_SetControl(actor, actor->base.onStanding, 0);
            SceneActorChase_SetBehavior(actor, 0);
        }
    }
}

void Mimic_OnAnimationStateChanged(struct ChaseActor *actor)
{
    struct ContactCollider *collider;

    if (SceneActorControl_TakeFlag(&actor->base.field2B2)) {
        SceneActorAnimation_SelectEntryFlags(
            actor, 0, SceneActor_GetDirectionFlags(actor->base.body.direction));
        collider = &actor->base.colliderB;
        collider->flags |= 4;
    }
}

void SceneActor_WaitForCategoryAttachment(struct ChaseActor *actor, s32 frame)
{
    struct ContactCollider *collider;

    if (SceneActorControl_TakeFlag(&actor->base.field2B2)) {
        SceneActorAnimation_SelectEntryFlags(
            actor, 0, SceneActor_GetDirectionFlags(actor->base.body.direction));
        collider = &actor->base.colliderB;
        collider->flags |= 4;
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

// confidence=low: Mimic defeat blink inferred from neighboring behavior callbacks.

void Mimic_UpdateDefeatBlink(struct ChaseActor *actor, s32 frame)
{
    s32 values[8];
    struct ContactPackedVector range;
    struct ScriptUtilityArguments arguments;
    if (SceneActorReaction_TakePrepared(actor))
        SceneActorAnimation_SelectEntryFlags(
            &actor->base, 10, SceneActor_GetDirectionFlags(actor->base.body.direction));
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
        SceneActorChase_SetState(actor, 1, 0, 2);
        ((struct ActorSprite *)actor->base.drawable)->flags |= 1;
        ActorShadow_Disable(actor->base.shadow);
        SceneActorBehavior_CallTerrainScript(actor);
        script = actor->base.script1F8;
        if (script) {
            values[0] = actor->base.body.position.x;
            values[1] = actor->base.body.position.y;
            values[2] = actor->base.body.position.z;
            values[3] = actor->base.parameters1FC[0];
            values[4] = actor->base.parameters1FC[1];
            values[5] = actor->base.parameters1FC[2];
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

static inline u8 AtRest(s32 x, s32 z)
{
    if (!x && !z)
        return 1;
    return 0;
}

static inline void SetFlags(u16 *flags, u16 mask)
{
    *flags = mask | *flags;
}

void Mimic_ConvergeAndTurn(struct ChaseActor *actor)
{
    s16 *px, *pz;
    s32 x, z;
    u8 mask;
    if (SceneActorControl_TakeFlag(&actor->base.field2B2)) {
        SceneActorAnimation_SelectEntryFlags(
            (void *)actor, 3, SceneActor_GetDirectionFlags(actor->base.body.direction));
        SceneActorChase_SetReactionFlags(actor, 0x10);
    }
    x = SceneActorDisplacement_ReadAxis(actor->base.reactionStart.x, &actor->base.reactionEnd.x,
                                        &px);
    z = SceneActorDisplacement_ReadAxis(actor->base.reactionStart.z, &actor->base.reactionEnd.z,
                                        &pz);
    if (x > 200)
        x = 200;
    else if (x < -200)
        x = -200;
    if (z > 200)
        z = 200;
    else if (z < -200)
        z = -200;
    actor->base.body.motion.x += x;
    actor->base.body.motion.z += z;
    *px += x;
    *pz += z;
    if (AtRest(x, z) && actor->base.restart) {
        u16 *flags;
        u32 hit;
        struct SceneActorChaseTracking *tracking;
        SceneActorChase_ClearBits(&actor->base.motionFlags, 0x20);
        hit = gEngineFlags & 0x4800;
        flags = &actor->base.motionFlags;
        if (SceneActorChase_Test(hit, hit)) {
            if (!SceneActorTarget_TrySelectNearestParticipant(actor)) {
                SceneActor_ResetCollisionReaction(actor);
                return;
            }
        } else {
            SceneActorChase_TrackPlayer(actor);
        }
        tracking = &actor->base.tracking;
        if (tracking->target) {
            struct ContactPosition d;
            MovementCurve_SubtractPositions(&d, &actor->base.body.position,
                                            &tracking->target->position);
            actor->base.body.direction = actor->base.tracking.heading = Math_Atan2(d.x, d.z);
            SetFlags(&actor->group.common.gate.flags, 4);
            SetFlags(flags, 0x80);
            actor->group.common.gate.counter = actor->group.common.gate.duration;
            SceneActorChase_ClearBits(&((struct Mimic *)actor->base.context)->reactionFlags, 1);
            mask = 8;
            tracking->flags |= mask;
            SceneActorChase_SetBehavior(actor, 2);
        } else {
            SceneActorChase_SetBehavior(actor, 0);
        }
    }
    SceneActorChase_SetActorFlags(actor, 0x2000);
}

// confidence=low: resets Mimic pursuit state and advances its idle drawable.

void Mimic_ResetPursuitDrawable(struct ChaseActor *actor)
{
    struct Mimic *context = actor->base.context;
    struct SceneActorControlMotionDrawable *drawable;
    context->timer = 0;
    context->reactionFlags = 0;
    if (SceneActorChase_Test(gEngineFlags, 0x4800)) {
        context->origin = actor->base.body.position;
        context->originCell = SceneActorTerrain_GetCellIndex(&actor->base.body.position);
    }
    SceneActorAnimation_SelectEntryFlags(&actor->base, 0,
                                         SceneActor_GetDirectionFlags(actor->base.body.direction));
    drawable = actor->base.drawable;
    DisplaySequence_StepState(drawable, &drawable->sequence);
}

void Mimic_OnAttackContact(u8 *unused, struct ContactCollider *obj, struct ChaseActor *actor)
{
    int mask;
    u32 *flags;
    if ((SceneActor_ActionsBlocked(actor) == 0) && (obj->contactFlags & 0xF)) {
        actor->base.counter304 = obj->collisionId;
        flags = &actor->base.statusFlags;
        mask = 0xFEFFFFFF;
        *flags &= mask;
    }
}

void Mimic_OnBodyContact(void *a, s32 b, void *actor)
{
    SceneActorReaction_HandleColliderContact(a, b, actor);
}

void Mimic_InitProfile(struct ChaseActor *actor)
{
    actor->base.profileId = SceneActorProfiles_FindOrAdd(actor->base.category, 0);
}

// confidence=low: drops the acquired target when its response cooldown expires.

void Mimic_ResetExpiredTarget(struct ChaseActor *actor)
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
        actor->base.field2C2 = 0x40;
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
        SceneActorChase_SetBehavior(actor, 17);
    }
}

void SceneActor_InitializeReactionColliders(void *p)
{
    struct ContactPosition bounds, offset;
    bounds.x = 50;
    bounds.y = 30;
    bounds.z = 50;
    offset.x = 0;
    offset.y = 40;
    offset.z = 0;
    SceneActorCollision_InitAttack(p, &bounds, &offset, Mimic_OnAttackContact, 0, p);
    bounds.x = 80;
    bounds.y = 120;
    bounds.z = 80;
    offset.x = 0;
    offset.y = 120;
    offset.z = 0;
    SceneActorCollision_InitBody(p, &bounds, &offset, Mimic_OnBodyContact, p);
}

static inline s32 Square(s32 x)
{
    return x * x;
}

u8 SceneActor_FindNearbyActivePlayer(struct ChaseActor *actor)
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
            struct SceneVec *source = &player->position;
            s32 x;
            s16 deltaZ;
            delta->x = (u16)source->x - (u16)position->x;
            delta->y = (u16)source->y - (u16)position->y;
            delta->z = (u16)source->z - (u16)position->z;
            x = Square(delta->x);
            deltaZ = delta->z;
            if (x + (Square(deltaZ)) <= 0x2400) {
                struct Player *nearby = *cursor;
                if (nearby->inputKeys[1] & 1) {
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

u8 Mimic_TryTargetRoute(struct ChaseActor *actor)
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

// confidence=low: retries the saved pursuit goal and selects idle behavior on failure.

u8 Mimic_TryPursuitRoute(struct Mimic *mimic)
{
    u32 output;
    if (SceneActorChase_TryRoute(mimic, mimic->chase.group.route, &mimic->chase.base.body.position,
                                 &mimic->origin))
        output = 1;
    else {
        SceneActorChase_SetBehavior(mimic, 17);
        output = 0;
    }
    return output;
}

void Mimic_BeginTargetResponse(struct ChaseActor *actor)
{
    u16 *h;
    s32 mask;
    u16 *p;
    actor->base.body.direction = actor->base.tracking.heading;
    SceneActorAttachment_ReplaceResponseSlot(actor, 0, 0, actor->base.category);
    SceneActorBehavior_CallActionScript((u8 *)actor);
    h = (u16 *)&actor->group.common.gate.flags;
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
    p = &((struct Mimic *)actor->base.context)->reactionFlags;
    mask = -2;
    mask &= *p;
    *p = mask;
}

/* Every quadrant has a case, but the switch keeps a default path that falls off the end with no
 * return statement; r0 still holds direction there, as in the ROM. */

u32 SceneActor_GetDirectionFlags(s32 direction)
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

/* Mimic_UpdateIdleState: Empty hook near Mimic behavior helpers with idle role tentative */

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

s32 SceneActor_AcquireCollisionTarget(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    struct SceneActorChaseTarget *target;
    s32 d;
    if (!SceneActorChase_TrackingFlags(&actor->base.tracking, 2))
        return 0;
    if ((s32)actor->base.counter304 > 0) {
        setTargetFlags(actor);
        actor->base.tracking.target =
            SceneActorContacts_FindObjectById((u16)actor->base.counter304);
        return 1;
    }
    if (collisionMode()) {
        if (SceneActor_FindNearbyActivePlayer(actor)) {
            setTargetFlags(actor);
            return 1;
        }
        if (SceneActor_IsCollisionTargetUnavailable(actor))
            return 0;
    } else {
        d = actor->base.body.position.y - gPlayers[0]->position.y;
        if (d < 0)
            d = -d;
        if (d > 0x200)
            return 0;
        if (SceneActor_FindNearbyActivePlayer(actor)) {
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

static inline u8 reactionStarted(struct ChaseActor *actor, struct SceneActorReactionMotion **out)
{
    struct SceneActorReactionMotion *motion = (void *)&actor->base.tracking.target;
    u32 mask = 8;
    u32 flags = motion->flags & mask;
    *out = motion;
    if (flags)
        return 1;
    return 0;
}

static inline s32 motionSquared(struct ContactPosition *motion)
{
    return motion->x * motion->x + motion->y * motion->y + motion->z * motion->z;
}

void SceneActor_PrepareStationaryReaction(struct ChaseActor *actor)
{
    struct SceneActorReactionMotion *motion;
    s32 offset;
    if (SceneActorChase_QueryMotionFlags(actor, 0x80)) {
        actor->group.common.gate.counter = actor->group.common.gate.duration;
        return;
    }
    if (reactionStarted(actor, &motion))
        return;
    if (motionSquared(&actor->base.secondaryMotion) ||
        (offset = *(s16 *)&actor->base.heightOffset)) {
        Mimic_BeginTargetResponse(actor);
    } else {
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0x10);
        SceneActorChase_SetPhase(actor, 1, 0);
    }
    {
        u32 mask = 8;
        mask |= motion->flags;
        motion->flags = mask;
    }
}

// confidence=low: tests whether the collision target is absent or its player is unavailable.

u8 SceneActor_IsCollisionTargetUnavailable(struct ChaseActor *actor)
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

void SceneActor_ResetCollisionReaction(struct ChaseActor *actor)
{
    struct SceneActorChaseTracking *motion;
    struct SceneActorRegistryControl *control;
    u16 *flags;
    u32 mask;
    SceneActorTerrain_EnterState(actor, 0, 0, 0x11);
    SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0x10);
    motion = &actor->base.tracking;
    motion->target = NULL;
    actor->base.field2C2 = 0x40;
    actor->group.common.gate.flags = 0;
    actor->group.common.gate.counter = 0;
    flags = &actor->base.motionFlags;
    mask = ~0x380;
    mask &= *flags;
    *flags = mask;
    {
        s32 mask = ~0x18;
        mask &= motion->flags;
        motion->flags = mask;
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
}

u8 Mimic_StartHitReaction(struct ChaseActor *actor)
{
    struct Mimic *context = actor->base.context;
    if (actor->base.reactionSoundVariant == 0)
        Sound_PlaySong(0x211);
    else
        Sound_PlaySong(0x13E);
    if (actor->base.hitReactionFlags & 0xC0000) {
        SceneActorChase_SetControl(actor, actor->base.onReaction, 0x12);
        SceneActorTerrain_EnterState(actor, 3, 0, 0);
        return 1;
    }
    SceneActorChase_ClearBits(&actor->base.motionFlags, 0x20);
    if (actor->base.tracking.target) {
        if (HasMode(actor->base.context)) {
            SceneActorChase_SetReactionFlags(actor, 0x80);
            SceneActorChase_ClearBits(&((struct Mimic *)actor->base.context)->reactionFlags, 1);
        } else if (actor->base.health < context->healthThreshold) {
            SceneActorChase_SetReactionFlags(actor, 0x80);
            SceneActorChase_ClearBits(&((struct Mimic *)actor->base.context)->reactionFlags, 1);
        }
    }
    return 0;
}

// confidence=low: action callback resets response and selects behavior two on entry.

void Mimic_BeginActionResponse(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeStateEntry(actor)) {
        Mimic_BeginTargetResponse(actor);
        SceneActorChase_SelectState(actor, 0, 0, 2);
        SceneActorChase_ResetStateEntry(actor);
    } else
        actor->base.counter2AC++;
}
static void *sMimicAltBehaviorHandlers[] = {
    Mimic_BeginActionResponse,
};

void Mimic_InitActionTable(struct ChaseActor *actor)
{
    actor->base.alternateBehaviorCallbacks = sMimicAltBehaviorHandlers;
}

s32 Mimic_UpdateBehavior(struct ChaseActor *actor)
{
    Callback_InvokeActor(actor, actor->base.stateCallbacks[actor->base.state2A8]);
    SceneActorControl_DispatchControl(actor);
    Mimic_UpdateReactionState(actor);
    return 1;
}

s32 Mimic_OnUpdate(struct ChaseActor *actor)
{
    SceneActor_UpdateBehaviorCallbacks(actor);
    return 0;
}

s32 Mimic_ReleaseResources(struct ChaseActor *actor)
{
    SceneActorEffects_ReleaseResources(actor);
    return 0;
}

static inline void MimicInit_InitializeBody(void *object, u32 *fill)
{
    struct ChaseActor *arg0 = object;
    struct SceneActorChaseGroup *group = &arg0->group;
    struct SceneActorBody *body = &arg0->base.body;
    struct ContactPosition origin;
    s32 mode, secondLimit, firstLimit, gateDuration, variant;
    struct SceneActorRegistryRoute *rt;
    arg0->base.behaviorFlags = 0;
    arg0->base.statusFlags = 0;
    arg0->base.enabled = 0;
    arg0->base.field2E8 = 8;
    arg0->base.placementFlags = MonsterInit_ReadKeywordHalfword('M', 0);
    arg0->base.field2C2 = 0x40;
    MonsterInit_ClearPosition(fill, &origin);
    mode = Script_GetKeywordValue('N', 0);

    MonsterInit_ReadAttacks(arg0);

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
    MonsterInit_ReadTargeting(&arg0->base.tracking);
    if (Script_GetKeywordValue('b', 0))
        MonsterInit_SetStatusFlags(arg0, 0x200);
    arg0->base.script1F0 = MonsterInit_ReadKeywordHalfword('F', 0);
    arg0->base.scriptId = MonsterInit_ReadKeywordHalfword('R', 0);

    if (Script_SeekToKeyword('A')) {
        MonsterInit_SetInitialHealth(arg0, MonsterInit_ReadHalfword(0));
        group->halfHealth = MonsterInit_Half(MonsterInit_GetInitialHealth(arg0));
        arg0->base.field9E = MonsterInit_ReadByte(0);
        arg0->base.defense = MonsterInit_ReadByte(0);
        arg0->base.contactReward = MonsterInit_ReadByte(0);
        arg0->base.fieldA2 = MonsterInit_ReadHalfword(0);
        arg0->base.fieldA4 = MonsterInit_ReadHalfword(0);
    }

    MonsterInit_InitializeHealth(arg0, MonsterInit_GetInitialHealth(arg0), firstLimit, secondLimit);

    if (Script_SeekToKeyword('X')) {
        arg0->base.experience = MonsterInit_ReadWord(0);
        arg0->base.fieldA1 = MonsterInit_ReadByte(0);
    }
    arg0->base.hudKind = MonsterInit_ReadKeywordHalfword('K', 2);
    variant = (s16)Script_GetKeywordValue('V', -1);
    if (variant < 0)
        variant = 0xFFFF;
    arg0->base.hudLabel = variant;
    if (Script_GetKeywordValue('H', 0))
        MonsterInit_SetStatusFlags(arg0, 0x800);
    if (Script_GetKeywordValue('L', 0))
        MonsterInit_SetStatusFlags(arg0, 0x8000);

    SceneBody_Init(body, mode, &origin, 0, 4, arg0);
    rt = &group->homeRoute;
    if (MonsterInit_ReadRoute(arg0, group, rt)) {
        MonsterInit_SnapToRoute(&arg0->base.body.position, rt);
        MonsterInit_DrawablePosition(arg0);
        arg0->base.body.direction = Route_GetCurrentPointFacing(rt);
    }

    if (MonsterInit_TestMotionFlags(arg0, 0x200))
        TargetRegistry_RegisterActor(&group->common.placement, body,
                                     SceneActorReaction_SetMotionMode);
    SceneBody_SetSprite(body, MonsterInit_GetDrawableKind(arg0) == 0 ? arg0->base.drawable : 0);
    if (MonsterInit_GetCategory(arg0) == 0x15)
        SceneBody_SetMovementProbe(body, ((struct Mimic *)arg0)->chase.base.movementProbe, 0x3C,
                                   0x3C);
    else
        SceneBody_SetMovementProbe(body, ((struct Mimic *)arg0)->chase.base.movementProbe, 0x40,
                                   0x40);

    group->common.bodyId = arg0->base.body.id;
    group->common.bodyPosition = &arg0->base.body.position;
}

static inline void MimicInit_InstallCompletionCallbacks(struct ChaseActor *arg0)
{
    arg0->base.onMessage = SceneActorScript_OnCommand;
    arg0->base.update = (SceneActorResultCallback)Mimic_OnUpdate;
    arg0->base.destroy = (SceneActorResultCallback)Mimic_ReleaseResources;
}

static inline void MimicInit_SetPaletteBank(struct ChaseActor *actor, u16 palette)
{
    actor->base.paletteBank = palette;
}

static inline void MimicInit_InstallRoutes(struct ChaseActor *actor)
{
    actor->base.routeReset = Mimic_ResetPursuitDrawable;
    actor->base.reactionGate = SceneActor_PrepareStationaryReaction;
}

static inline void MimicInit_InitializeTerrainCell(struct ChaseActor *actor, s32 cell)
{
    actor->base.terrainCell = cell;
    actor->base.previousTerrainCell = cell;
}

s32 Mimic_Init(void *object)
{
    struct Mimic *instance = object;
    struct ChaseActor *actor = object;
    struct SceneActorChaseGroup *group = &instance->chase.group;
    struct SceneActorBody *body = &instance->chase.base.body;
    // concession-ok(const-local): Both CpuSet fills read the same fixed source word.
    u32 zero;
    struct ContactPosition tmp;
    u32 flag;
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
        if (MonsterInit_GetCategory(actor) == 0x11 || MonsterInit_GetCategory(actor) == 0x17) {
            u8 *priority = &((struct ActorSprite *)heap)->priority;
            *priority = 1;
        }
        actor->base.body.direction = 0;
    } else {
        u8 *heap;
        actor->base.drawable = Heap_Alloc(0x80);
        Memory_Clear(actor->base.drawable, 0x80);
        heap = MonsterInit_Drawable(actor);
        MonsterInit_ClearPosition(&zero, &tmp);
        MonsterInit_InitializeWidget(heap, 0xCB05, 0x3876, &tmp);
        actor->base.animationIndex = 0xFF;
    }
    MimicInit_InitializeBody(instance, &zero);
    instance->healthThreshold = MonsterInit_GetHealth(actor) >> 1;
    actor->base.body.direction = Script_GetKeywordValue('d', 0);
    instance->leapSpeed = Script_GetKeywordValue('s', 10);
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
    instance->origin = actor->base.body.position;
    instance->originCell = actor->base.terrainCell;
    MonsterInit_ReadPalette(actor, 0x304, 0x192);
    MimicInit_SetPaletteBank(actor, 0x306);
    SceneActor_InitializeReactionColliders(actor);
    MonsterInit_InstallOpaqueContactCallbacks(
        actor, Mimic_UpdateBehavior, 0, 0, SceneActor_EnterFlaggedEntryPhase,
        Mimic_OnAnimationStateChanged, 0, Mimic_ConvergeAndTurn, Mimic_UpdateDefeatBlink,
        SceneActorReaction_OnEnemyDefault, SceneActor_AcquireCollisionTarget,
        SceneActorTarget_ResolvePendingObject, SceneActorReaction_ResolvePlacementDamage,
        Mimic_StartHitReaction);
    MonsterInit_InitializeGroupWithBounds(group, &instance->routeProbe, &instance->destination, 0,
                                          0, Mimic_OnBehaviorComplete, 0, 1, body);
    MimicInit_InstallRoutes(actor);
    MonsterInit_SetBehaviorFlags(actor, 0x400200);
    MonsterInit_SetStatusFlags(actor, 8);
    MonsterInit_SetMotionFlags(actor, 0x40);
    SceneActorBehavior_InitializeShadow(actor);
    SceneActorTerrain_ReadScriptParameters(actor);
    flag = 0;
    if (MonsterInit_TestMotionFlags(actor, 4)) {
        MonsterInit_SetStatusFlags(actor, 0x2000);
        flag = 1;
    }
    if (flag != 1) {
        SceneActorTerrain_EnterState(actor, 0, 0, 0);
        MonsterInit_SetControl(actor, MonsterInit_GetStandingControl(actor), 0);
    }
    MonsterInit_InitializeRegion(actor);
    if (MonsterInit_TestMotionFlags(actor, 0x40))
        MonsterInit_MaskColliderFlags(&actor->base.colliderA, ~0x100);
    if (Script_GetKeywordValue('S', 0) != 0 || !MonsterInit_IsInCurrentRegion(actor))
        SceneActorPlacement_HideActor(actor, 0);
    SceneActorAnimation_SelectDirectionalEntry(actor, 0);
    if (actor->base.drawableKind == 0)
        DisplaySequence_Step(actor->base.drawable);
    else
        Anim_Step(&((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile,
                  actor->base.drawable);
    MonsterInit_ClearReceiver(actor);
    lift = Script_GetKeywordValue('f', 0);
    if (lift) {
        actor->base.heightOffset = lift;
        MonsterInit_SetControl(actor, SceneActor_RestoreSavedTargetOnCompletion, 0x26);
        SceneActorTerrain_EnterState(actor, 3, 0, 0);
    }
    SceneActorBehavior_InstallCallbackTables(actor);
    Mimic_InitBehaviorTable(actor);
    Mimic_InitActionTable(actor);
    actor->base.field2E8 = 0;
    MonsterInit_SaveControl(MonsterInit_SavedControlOf(actor), actor);
    MimicInit_InstallCompletionCallbacks(actor);
    if (!SceneActorRegistry_LinkActor(actor))
        return -1;
    return 0;
}

void Mimic_Create(void)
{
    u8 *p = Heap_Alloc(sizeof(struct Mimic));
    if (p != 0) {
        Memory_Clear(p, sizeof(struct Mimic));
        if (Mimic_Init(p) < 0) {
            Mimic_ReleaseResources(p);
            Heap_Free(p);
        }
    }
}
