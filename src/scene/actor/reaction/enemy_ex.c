// Enemy reactions: the original eneex.c (its __FILE__ string names it). One copy of the
// literal "eneex.c" is read by the first and last functions, so the three were one file.
#include "scene/actor/scene_actor_behavior.h"
#include "scene/actor/scene_actor_reset.h"
#include "scene/collision/scene_actor_contact_list.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/collision/scene_actor_contact_response.h"

void SceneActorAttachment_ReplaceResponseSlot(void *, u32, u32, u32);

void SceneActorReaction_ResetResponseState(void *, const void *, u32);

void SceneActorControl_OnIdle(u8 *);

static inline u16 *CounterAddress(u32 inputOffset)
{
    u8 *base = (void *)gGameState;
    u32 offset = inputOffset;
    return (void *)(base + offset);
}

static inline void IncrementCounter(u16 *counter)
{
    u32 value = *counter;
    if (*(s16 *)counter <= 9998)
        *counter = value + 1;
    else
        *counter = 9999;
}

void SceneActorTarget_ResetContactResponse(struct RoomActor *inputActor)
{
    struct ChaseActor *a = (void *)inputActor;
    struct SceneActorChaseGroup *group = &a->group;
    struct RoomActor *actor;
    u32 slot;
    u32 zero;
    zero = SceneActorChase_TrackingFlags(&a->base.tracking, 8);
    if (zero)
        return;
    {
        u32 mask = 0x1000;
        u32 bits = a->base.motionFlags;
        bits &= mask;
        if (bits) {
            SceneActorContacts_ReleaseNode(a->group.contactNode);
            a->base.motionFlags &= ~mask;
            a->group.contactNode = (void *)zero;
        }
    }
    {
        struct SceneActorRegistryControl *control = &group->common.control;
        SceneActorChase_AndWordFlags(&a->base.behaviorFlags, ~0x141C0);
        control->targetId = zero;
        control->field14 = zero;
        control->timer = zero;
    }
    SceneActorReaction_ResetResponseState(&group->saved, "eneex.c", 0x60D);
    {
        void *control = SceneActorControl_OnIdle;
        u32 kind = 16;
        u32 one;
        u32 clearMask;
        {
            u8 *field = &a->base.field2B2;
            one = 1;
            *field = one;
        }
        a->base.stepDone = 0;
        a->base.controlKind = kind;
        a->base.target = control;
        a->base.field2C8 = zero;
        {
            u32 *field = &a->base.pendingControlFlags;
            clearMask = ~1;
            *field &= clearMask;
        }
        a->base.pendingControl = zero;
        {
            u32 state = 3;
            u8 *field = &a->base.state2A8;
            *field = state;
        }
        a->base.phase2A9 = one;
        a->base.behavior2AA = 0;
        a->base.counter2AC = zero;
        a->base.field2B1 = one;
        {
            u32 mask = ~0x80;
            a->base.behaviorFlags &= mask;
        }
        a->base.motionFlags &= clearMask;
        {
            u32 mask = ~0x400;
            a->base.motionFlags &= mask;
        }
    }
    group->turn.turnsRemaining = -1;
    actor = &a->base;
    SceneActorAttachment_ReplaceResponseSlot(actor, 0, 0, actor->category);
    if (SceneActorChase_Test(gEngineFlags, 0x4800))
        return;
    {
        u32 mask = 0x8000;
        if (actor->statusFlags & mask)
            return;
    }
    slot = actor->tracking.target->playerIndex;
    if (slot == 0) {
        IncrementCounter(&gGameState->actorDefeatsByPlayer[0]);
        IncrementCounter(CounterAddress(0x530));
    } else if (slot == 1) {
        IncrementCounter(&gGameState->actorDefeatsByPlayer[1]);
    } else if (slot == 2) {
        IncrementCounter(&gGameState->actorDefeatsByPlayer[2]);
    } else if (slot == 3) {
        IncrementCounter(&gGameState->actorDefeatsByPlayer[3]);
    }
}

void SceneActorTarget_ResetContactResponse(struct RoomActor *);

s32 SceneActorTarget_ResolvePendingObject(struct ChaseActor *actor)
{
    struct ChaseActor *owner = actor;
    if (owner->base.counter304 > 0) {
        struct SceneActorChaseTracking *state = &owner->base.tracking;
        struct ContactPosition delta;
        struct ContactPosition *target;
        s32 x, z;
        u32 cell;
        SceneActorTarget_ResetContactResponse((void *)owner);
        {
            u16 *flags = &owner->group.common.gate.flags;
            u32 mask;
            mask = ~2;
            mask &= *flags;
            *flags = mask;
        }
        {
            u32 mask = 0x80;
            u16 *flags;
            flags = &owner->base.reactionFlags;
            mask |= *flags;
            mask &= ~0x100;
            *flags = mask;
        }
        {
            u32 flags = 0x10;
            flags |= state->flags;
            state->flags = flags;
        }
        {
            struct SceneActorChaseTarget *object =
                SceneActorContacts_FindObjectById(owner->base.counter304);
            state->target = object;
            x = object->position.x >> 8;
            z = object->position.z >> 8;
        }
        if (x < 0 || z < 0 || x >= gTerrainWidth || z >= gTerrainHeight)
            cell = 0;
        else
            cell = gTerrainMap->rows[z] + x;
        SceneActorContact_SaveTargetCell(owner, cell);
        {
            struct ContactPosition *out = &delta;
            struct ContactPosition *source = &owner->base.body.position;
            target = &state->target->position;
            out->x = target->x - source->x;
            out->y = target->y - source->y;
            out->z = target->z - source->z;
            owner->base.body.direction = Math_Atan2(delta.x, delta.z);
        }
        return 1;
    } else {
        struct SceneActorChaseTracking *state = &owner->base.tracking;
        if (SceneActorChase_TrackingFlags(state, 2)) {
            u32 mask = ~0x10;
            mask &= state->flags;
            state->flags = mask;
        }
        return 0;
    }
}

static inline void SceneActorTarget_UpdateContactRoute(struct ChaseActor *actor, u16 *motionFlags,
                                                       void *route, struct ContactPosition *source,
                                                       struct ContactPosition *target)
{
    s32 result = Nav_IsPositionInMesh(route, source, target);
    if (!result)
        SceneActorChase_ClearBits(motionFlags, 0x200);
    else {
        result = Terrain_ApplyBlocked(route, source, target);
        if (result) {
            if (result != 2)
                Memory_Clear(&actor->base.body.motion, 8);
        } else
            SceneActorChase_ClearBits(motionFlags, 0x200);
    }
}

// confidence=low: releases a prior contact, checks the route to the target cell,

// and starts the idle reaction when the target is inactive.

u8 SceneActorTarget_UpdateTrackedContact(struct ChaseActor *actor)
{
    struct SceneActorContactTracking *motion;
    struct SceneActorContactTracking *tracking;
    struct SceneActorChaseGroup *group;
    u16 zero;
    u16 *motionFlags;
    u16 *savedFlags;
    void *work;
    void **nodeSlot;
    struct SceneActorContactNode *contact;
    struct SceneActorContactTarget *target;
    u16 cell;
    u32 active;
    u32 *actionFlags;
    if (SceneActorContact_MotionFlags(actor, 0x10))
        return 0;
    if ((u8)Callback_InvokeActor(actor, actor->base.targetQuery))
        return 1;
    if (!SceneActorContact_TestTrackingOwned((void *)&actor->base.tracking, 1, &motion))
        return 0;
    motionFlags = SceneActorContact_MotionField(actor);
    {
        u16 flags = *motionFlags;
        zero = flags & 0x100;
    }
    savedFlags = motionFlags;
    if (zero)
        return 0;
    group = &actor->group;
    tracking = motion;
    nodeSlot = &actor->group.contactNode;
    if (!actor->base.tracking.limit)
        return 0;
    SCENE_ACTOR_CONTACT_FIND_CONTACT(contact, actor);
    if (!contact)
        return 0;
    if (SceneActorContact_QueryMotionField(actor, 0x1000, &work)) {
        SceneActorContacts_ReleaseNode(*nodeSlot);
        SceneActorChase_ClearBits(savedFlags, 0x1000);
        *nodeSlot = (void *)(u32)zero;
    }
    target = contact->object;
    motion->tracking.target = &target->target;
    cell = target->cell->index;
    work = actor;
    SceneActorChase_ClearFlagComponent(&group->common.gate.flags, 2);
    if (motion->active) {
        if (SceneActorChase_TrackingFlags(&motion->tracking, 8)) {
            if (SceneActorContact_SavedTargetCell(actor) != cell) {
                SceneActorTarget_UpdateContactRoute(actor, savedFlags, group->route,
                                                    &actor->base.body.position,
                                                    &tracking->tracking.target->position);
                actor->base.savedTargetCell = cell;
            }
        } else
            SceneActorTarget_ResetContactResponse((void *)actor);
        SceneActorChase_SetReactionFlags(actor, 0x80);
        SceneActorContact_SetTrackingFlags(motion, 0x10);
        return 0;
    }
    active = SceneActorContact_ReadActorFlags(actor, 0x80, &actionFlags);
    if (active)
        return 0;
    *actionFlags |= 0x80;
    SceneActorChase_ClearBits(motionFlags, 0x100);
    SceneActorReaction_ResetResponseState(&actor->group.saved, "eneex.c", 0x682);
    SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0x10);
    SceneActorChase_SetState(actor, 3, 1, 0);
    SceneActorChase_ClearBits(savedFlags, 0x400);
    actor->group.turn.turnsRemaining = -1;
    SceneActorAnimation_SelectDirectionalEntry((void *)SceneActorContact_ActorFromWork(&work), 0);
    actor->group.common.control.timer = 0xB4;
    SceneActorAttachment_ReplaceResponseSlot(actor, 0, 1, actor->base.category);
    SceneActorChase_SetReactionFlags(actor, 0x100);
    return 1;
}
