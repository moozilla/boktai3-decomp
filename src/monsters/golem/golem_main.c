#include "engine/math/random.h"
#include "monsters/scene_actor_init_group.h"
#include "scene/motion/scene_actor_gate.h"
#include "global.h"
#include "scene/motion/scene_actor_availability.h"
#include "effects/particles/scene_particle_burst_api.h"
#include "engine/engine.h"
#include "scene/collision/contact_actor.h"
#include "scene/actor/scene_actor_reset.h"
#include "scene/motion/scene_actor_chase.h"
#include "scene/motion/scene_actor_route.h"
#include "scene/motion/scene_actor_terrain.h"
#include "scene/actor/scene_actor_status.h"
#include "scene/motion/scene_actor_adjacent_cell.h"
#include "player/player.h"
#include "scene/collision/scene_actor_restoration.h"
#include "scene/actor/scene_actor_control_motion.h"
#include "scene/collision/scene_actor_contact_response.h"
#include "engine/video/display_sequence_inline.h"
#include "scene/motion/scene_actor_chase_reaction.h"
#include "scene/actor/scene_actor_reaction.h"
#include "scene/motion/scene_actor_turn.h"
#include "engine/video/display_sequence.h"
#include "npc/manager/scene_actor_animation.h"
#include "objects/scene_object.h"
#include "monsters/golem/golem.h"
#include "monsters/golem/golem_charge.h"
#include "scene/collision/scene_actor_delayed_response.h"
#include "scene/actor/scene_actor_init_actor.h"
#include "scene/motion/scene_actor_chase_shared.h"

void Golem_CenterPositionInCell(struct ContactPosition *position)
{
    position->x = (position->x & ~0xFF) + 0x80;
    position->y = (position->y & ~0xFF) + 0x80;
    position->z = (position->z & ~0xFF) + 0x80;
}

s32 Terrain_ApplyBlocked(void *, struct ContactPosition *, struct ContactPosition *);

static inline u32 Cell(s32 x, s32 z)
{
    if ((((x < 0) || (z < 0)) || (((u32)x) >= gTerrainWidth)) || (((u32)z) >= gTerrainHeight))
        return 0;
    return gTerrainMap->rows[z] + x;
}

/* Line the roll up with the grid: route from the body to rollTarget; when the route's
 * destination lies in another cell, move it onto the body's row or column (whichever axis is
 * shorter), point rollHeading at it in a cardinal direction, and stop the body's motion when the
 * destination is off that heading. A blocked route ends the roll (stamina 0). Called with the
 * Golem as its own context. */

s32 Golem_AlignRollTarget(struct Golem *golem)
{
    struct RoomActor *owner = &golem->chase.base;
    struct SceneActorChaseGroup *group = &golem->chase.group;
    struct SceneActorBody *body = &golem->chase.base.body;
    struct ChaseRouteProbe **route = &golem->chase.group.route;
    s32 found = Terrain_ApplyBlocked(*route, &body->position, &golem->rollTarget);
    if (found != 0) {
        s32 dx = (*route)->destination.x - body->position.x;
        s32 dz = (*route)->destination.z - body->position.z;
        u8 *heading;
        struct ContactPosition delta;
        if (Cell((*route)->destination.x >> 8, (*route)->destination.z >> 8) !=
            Cell(body->position.x >> 8, body->position.z >> 8)) {
            if ((dx < 0 ? -dx : dx) < (dz < 0 ? -dz : dz))
                group->route->destination.x = (body->position.x & (~0xFF)) + 0x80;
            else {
                struct ContactPosition *position = &body->position;
                group->route->destination.z = (position->z & (~0xFF)) + 0x80;
            }
        }
        dx = group->route->destination.x - body->position.x;
        dz = group->route->destination.z - body->position.z;
        {
            u8 angle = Math_Atan2(dx, dz);
            heading = &golem->rollHeading;
            *heading = angle;
        }
        *heading = (((*heading + 0x20) & 0xFF) >> 6) << 6;
        {
            struct ContactPosition *out = &delta;
            struct ContactPosition *from = &owner->body.position;
            struct ContactPosition *goal = &group->route->destination;
            s32 quadrant;
            delta.x = (u16)goal->x - (u16)from->x;
            out->y = (u16)goal->y - (u16)from->y;
            out->z = (u16)goal->z - (u16)from->z;
            quadrant = Math_Atan2(delta.x, out->z);
            quadrant = ((quadrant + 0x20) & 0xFF) >> 6;
            if (delta.x != -out->z && quadrant != *heading >> 6)
                Memory_Clear(&owner->body.motion, 8);
        }
    } else {
        golem->stamina = found;
    }
    return 1;
}

void Golem_ResetIdleControl(struct ChaseActor *actor);

void SceneActorControl_OnIdle(u8 *);

void Golem_RefreshMotionRoute(struct ChaseActor *actor)
{
    if (SceneActorChase_TrackingFlags(&actor->base.tracking, 8)) {
        SceneActorChase_ArmGate(actor);
        if (SceneActorChase_MotionFlags(actor, 0x100))
            return;
        Golem_ResetIdleControl(actor);
    } else {
        Chase_SetState(actor, 0, 1, 0);
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
    }
    MonsterInit_SetTargetingFlags(&actor->base.tracking, 8);
}

/* Golem_RestoreRoute: unless flags2D4 bit 0x100 is set, restores after a delay, records the follow-up control (chase when flags2D4 & 0x80, else the entry target) and routes back toward the chased object via the route point (provisional name) */

void Golem_RestoreRoute(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    void *flags;

    if (SceneActorContact_QueryMotionField(actor, 0x100, &flags))
        return;
    Chase_SetState(actor, 3, 1, 0);
    SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAfterDelay, 0xE);
    if (SceneActorTurn_Flags(flags, 0x80)) {
        actor->base.animationDurationScale = 0x20;
        SceneActorChase_GroupSetFlags(&actor->group, 4);
        SceneActorDelay_Prepare(&actor->group.response, group->common.gate.control, 0xC, 0x1E);
        if (SceneActorTurn_Flags(flags, 0x80)) {
            actor->group.common.gate.counter += 0x12C;
            if (actor->group.common.gate.counter > actor->group.common.gate.duration)
                actor->group.common.gate.counter = actor->group.common.gate.duration;
        }
    } else {
        SceneActorChase_SetActorFlags(actor, 0x10);
        actor->base.animationDurationScale = 0x20;
        SceneActorDelay_Prepare(&actor->group.response, actor->base.onAlternateEntry, 7, 0x3C);
    }
    SceneActorChase_SnapToRoute(group->destination, &group->homeRoute);
    group->destination->pad = 0;
    if (!Chase_TryRoute(actor, group->route, &actor->base.body.position,
                        &actor->base.tracking.target->position))
        Callback_InvokeActor(actor, group->fallback);
}

s32 Nav_IsPositionInMesh(void *, struct ContactPosition *, struct ContactPosition *);

/* Store the tracked target's position, snapped to its cell center, as the destination when the
 * route mesh reaches it and the cell is walkable (attributes 0x43 clear). */

void Golem_StoreTargetDestination(struct ChaseActor *actor)
{
    struct Golem *golem = actor->base.context;
    struct SceneActorChaseGroup *group = &actor->group;
    struct SceneActorChaseTarget *target = actor->base.tracking.target;
    u32 attributes = SceneActor_CellAttributes((SceneActorTerrain_GetCellIndex(&target->position)));
    if (!(attributes & 0x43)) {
        if (Nav_IsPositionInMesh(group->route, &actor->base.body.position,
                                 &actor->base.tracking.target->position)) {
            golem->targetDestination = actor->base.tracking.target->position;
            Golem_CenterPositionInCell(&golem->targetDestination);
        }
    }
}

static inline void Golem_SetFlags(struct Golem *golem, u32 flags)
{
    golem->golemFlags |= flags;
}

/* The same for a given position; it also holds the destination (GOLEM_FLAG_DESTINATION_SET). */

void Golem_SetReachableDestination(struct ChaseActor *actor, struct ContactPosition *destination)
{
    struct Golem *golem = actor->base.context;
    struct SceneActorChaseGroup *group = &actor->group;
    if (!((SceneActor_CellAttributes((SceneActorTerrain_GetCellIndex(destination)))) & 0x43)) {
        if (Nav_IsPositionInMesh(group->route, &actor->base.body.position, destination)) {
            golem->targetDestination = *destination;
            Golem_CenterPositionInCell(&golem->targetDestination);
            Golem_SetFlags(golem, GOLEM_FLAG_DESTINATION_SET);
        }
    }
}

void Golem_StoreTargetDestination(struct ChaseActor *actor);

static inline u8 Test(u32 value, u32 mask)
{
    if (value & mask)
        return 1;
    return 0;
}

/* Each frame: while charging or chasing (motion flags 0x180) a target that is not dazzled
 * (player status 0x20000), follow its position, unless a destination is being held. */

void Golem_TrackTargetDestination(void *object)
{
    struct ChaseActor *actor = object;
    struct Golem *golem = actor->base.context;
    u32 mask;

    mask = GOLEM_FLAG_DESTINATION_SET;
    if (Test(golem->golemFlags, mask))
        return;

    mask = 0x180;
    if (!(mask & actor->base.motionFlags))
        return;

    {
        struct Player *player = gPlayers[0];
        mask = 0x20000;
        if (player->statusFlags & mask)
            return;
    }

    if (!actor->base.tracking.target)
        return;

    Golem_StoreTargetDestination(actor);
}

void Golem_ResetIdleControl(struct ChaseActor *actor)
{
    SceneActorReaction_ResetResponseState(&actor->group.response, "golemcom.c", 0x22F);
    SceneActorChase_SelectState(actor, 0, 2, GOLEM_BEHAVIOR_BEGIN_ROLL);
    SceneActorChase_ResetStateEntry(actor);
    SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
}

s32 SceneActorProfiles_FindOrAdd(u32, u32);

void Golem_InitAnimationProfile(struct RoomActor *actor)
{
    actor->profileId = SceneActorProfiles_FindOrAdd(3, 0);
}

void Memory_Clear(void *, int);

void SceneActorMovement_ResolveRoutePosition(void *);

// confidence=low: resets golem combat counters and restarts the idle animation.

void Golem_ResetCombatState(struct ChaseActor *actor)
{
    struct Golem *golem = actor->base.context;
    golem->responseCount = 0;
    golem->golemFlags = 0;
    golem->field67C = 0;
    golem->speed = 0;
    golem->stamina = 0;
    golem->settleSpeed = 0;
    golem->pursuitFrames = 0;
    golem->dashMeter = 0;
    golem->windupFrames = 0;
    golem->facingQuadrant = 0;
    golem->stopPhase = 0;
    golem->rollHeading = 0;
    golem->settleFrames = 0;
    golem->previousHeading = 0;
    golem->slideDirection = 0;
    Memory_Clear(&golem->targetDestination, sizeof(golem->targetDestination));
    Memory_Clear(&golem->rollTarget, sizeof(golem->rollTarget));
    Memory_Clear(golem->unknown6A4, sizeof(golem->unknown6A4));
    Memory_Clear(golem->unknown674, sizeof(golem->unknown674));
    golem->shakeStrength = 0;
    golem->shakeTimer = 0;
    SceneActorMovement_ResolveRoutePosition(actor);
    SceneActorAnimation_SelectDirectionalEntry(&actor->base, GOLEM_ANIMATION_STAND);
    {
        struct SceneActorControlMotionDrawable *drawable = actor->base.drawable;
        DisplaySequence_StepState(drawable, &drawable->sequence);
    }
}

void Golem_ClearControlFlag(struct ChaseActor *actor)
{
    SceneActorChase_ClearWordFlags(&actor->base.statusFlags, 2);
}

u8 *TerrainModifiers_FindCellOverride(s32, s32);

void Golem_AccelerateForTerrain(struct ChaseActor *actor)
{
    struct Golem *motion = actor->base.context;
    u16 type = actor->base.terrainCell;
    u8 *entry = TerrainModifiers_FindCellOverride(type, 1);
    s32 maximum, acceleration;
    if (entry)
        entry += 4;
    else
        entry = (type * 4 + 12) + gTerrainMap->cells;
    if (*entry >> 4) {
        switch (actor->base.paletteOffset) {
            case 1:
            case 3:
            case 5:
                maximum = 320;
                acceleration = 11;
                break;
            case 0:
                maximum = 160;
                acceleration = 5;
                break;
            default:
                maximum = 256;
                acceleration = 8;
                break;
        }
    } else {
        switch (actor->base.paletteOffset) {
            case 1:
            case 3:
            case 5:
                maximum = 448;
                acceleration = 22;
                break;
            case 0:
                maximum = 320;
                acceleration = 10;
                break;
            default:
                maximum = 384;
                acceleration = 16;
                break;
        }
    }
    if (motion->speed < maximum)
        motion->speed += acceleration;
    else
        motion->speed = maximum;
}

s32 Callback_InvokeActor(void *, void *);

u8 Golem_InvokeEnabledBehavior(struct ChaseActor *actor)
{
    u8 r;
    if (SceneActorChase_QueryMotionFlags(actor, 0x100))
        r = Callback_InvokeActor(actor, actor->base.targetQuery);
    else
        r = 0;
    return r;
}

static u16 sGolemAnimationCodes[] = {0x12C, 0x132, 0x0, 0x168, 0x12C, 0x132, 0x0, 0x168};

u16 Golem_GetAnimationSound(struct ChaseActor *actor)
{
    struct SceneActorControlMotionDrawable *drawable = actor->base.drawable;
    struct DisplaySequenceState *sequence = &drawable->sequence;
    struct DisplaySequenceState *wrapped = sequence;

    if (sequence->elapsed == 0) {
        MonsterInit_SetStatusFlags(actor, 0x10000);
        if (sequence->index <= 7)
            return sGolemAnimationCodes[sequence->index];
        if ((u16)(sequence->index - 8) <= 7)
            return sGolemAnimationCodes[wrapped->index - 8];
    }
    return 0;
}

/* Release a held destination once the Golem is out of the charge (motion flag 0x100), unless
 * it is in control kind 9 or in state 0, phase 2, behavior 0 (Golem_BeginRoll). */

void Golem_ClearDestinationFlag(struct ChaseActor *actor)
{
    struct Golem *golem;
    if (actor->base.controlKind == 9)
        return;
    if (SceneActorChase_QueryMotionFlags(actor, 0x100))
        return;
    if ((*(const u32 *)&actor->base.state & 0x00FFFFFF) == 0x200)
        return;
    golem = actor->base.context;
    SceneActorChase_ClearWordFlags(&golem->golemFlags, GOLEM_FLAG_DESTINATION_SET);
}

void SceneActorCollision_InitBody(u8 *, struct ContactPackedVector *, struct ContactPackedVector *,
                                  void (*)(void), u8 *);

void SceneActorCollision_InitAttack(u8 *, struct ContactPackedVector *,
                                    struct ContactPackedVector *, void (*)(void), u32, u8 *);

void Golem_OnBodyCollision(void *, void *, void *);

void Golem_OnAttackCollision(struct ContactCollider *self, struct ContactCollider *other,
                             struct ChaseActor *a);

void Golem_InitColliders(u8 *p)
{
    struct ContactPackedVector bodySize, bodyOffset, attackSize, attackOffset;
    bodySize.x = 64;
    bodySize.y = 128;
    bodySize.z = 64;
    bodyOffset.x = 0;
    bodyOffset.y = 128;
    bodyOffset.z = 0;
    SceneActorCollision_InitBody(p, &bodySize, &bodyOffset, Golem_OnBodyCollision, p);
    attackSize.x = 64;
    attackSize.y = 120;
    attackSize.z = 64;
    attackOffset.x = 0;
    attackOffset.y = 128;
    attackOffset.z = 0;
    SceneActorCollision_InitAttack(p, &attackSize, &attackOffset, Golem_OnAttackCollision, 0, p);
}

void Collider_SetAttackProperties(void *, u32, u32, u32, u32, u32);

s32 Div(s32, s32);

static inline u32 Flag(struct ChaseActor *a, u32 m, u32 off)
{
    return off == 0x2D4 ? *(u16 *)((u8 *)a + off) & m : *(u32 *)((u8 *)a + off) & m;
}

void Golem_UpdateAttackProperties(struct ChaseActor *actor)
{
    struct Golem *state = actor->base.context;
    struct SceneActorRegistryControlGroup *group = &actor->group.common;
    if (SceneActor_ActionsBlocked(actor))
        return;
    if (SceneActorChase_QueryMotionFlags(actor, 0xA027))
        return;
    if (SceneActorChase_QueryMotionFlags(actor, 0x10)) {
        struct ContactCollider *c = &actor->base.colliderB;
        c->contactFlags = 0x20;
        c->flags = 0x2001;
        {
            u16 power = actor->base.attacks.first[2];
            u16 response = actor->base.attacks.second[2];
            u32 reaction = actor->base.attacks.flags[2] | 0x200004;
            u16 value = actor->base.attacks.parameter[2];
            Collider_SetAttackProperties(c, power, response, 0, reaction, value);
        }
        SceneActorChase_SetReactionFlags(actor, 0x4000);
    } else if (SceneActorChase_QueryMotionFlags(actor, 0x100)) {
        s32 speed = state->speed;
        s32 scale;
        s32 power, response;
        struct ContactCollider *c;
        if (speed >= 0)
            speed >>= 5;
        else
            speed = -(-speed >> 5);
        scale = speed;
        if (scale > 20)
            scale = 20;
        else if (scale < 10)
            scale = 10;
        power = Div(actor->base.attacks.first[1] * scale, 10);
        response = Div(actor->base.attacks.second[1] * (scale >> 1), 10);
        c = &actor->base.colliderB;
        {
            u32 flags = 0x2301;
            c->flags = flags;
            c->contactFlags = 0;
        }
        {
            u32 reaction = actor->base.attacks.flags[1] | 0x40000;
            u16 value = actor->base.attacks.parameter[1];
            Collider_SetAttackProperties(c, power, response, 0x400, reaction, value);
        }
        MotionTarget_SetFlag(&group->motionTarget, MOTION_TARGET_UNAVAILABLE);
        SceneActorChase_SetReactionFlags(actor, 0x4000);
    } else {
        struct ContactCollider *c = &actor->base.colliderB;
        c->flags = 0x2001;
        c->contactFlags = 0x10;
        {
            u16 power = actor->base.attacks.first[0];
            u16 response = actor->base.attacks.second[0];
            u32 reaction = actor->base.attacks.flags[0];
            u16 value = actor->base.attacks.parameter[0];
            Collider_SetAttackProperties(c, power, response, 0, reaction, value);
        }
        return;
    }
}

s32 Math_Atan2(s32, s32);

static inline void RecordContact(struct ChaseActor *a, struct ContactCollider *other)
{
    if (!SceneActor_ActionsBlocked(a) && (other->contactFlags & 15)) {
        a->base.spottedObjectId = other->collisionId;
        SceneActorChase_ClearWordFlags(&a->base.statusFlags, ROOM_ACTOR_STATUS_INTERACTING);
    }
}

static inline u8 IsFrontal(u8 direction, struct ContactCollider *other)
{
    s32 a, b, delta;
    {
        struct Player *owner = other->owner;
        if (!SceneActorChase_Bits32(&owner->statusFlags, 8))
            return 1;
    }
    a = (direction + 0x20) & 255;
    a = a >= 0 ? a >> 6 : -(-a >> 6);
    b = (other->direction + 0x20) & 255;
    b = b >= 0 ? b >> 6 : -(-b >> 6);
    delta = a - b;
    if (delta < 0)
        delta = -delta;
    if (delta == 2)
        return 1;
    return 0;
}

static inline u8 Coop(void)
{
    if (gEngineFlags & 0x4800)
        return 1;
    return 0;
}

static inline void Golem_AddDashImpact(struct Golem *state)
{
    u16 *p = &state->dashMeter;
    *p += 200;
    if (*p > 400)
        *p = 400;
}

void Golem_OnAttackCollision(struct ContactCollider *self, struct ContactCollider *other,
                             struct ChaseActor *actor)
{
    struct ChaseActor *base = actor;
    struct Golem *state = actor->base.context;
    struct ContactPosition origin;
    struct ContactPosition delta;
    if (SceneActor_ActionsBlocked(actor))
        return;
    origin = *(struct ContactPosition *)&self->x;
    switch ((s32)((base->base.body.direction + 0x20) & 255) >> 6) {
        case 0:
            origin.x -= 256;
            break;
        case 1:
            origin.z -= 256;
            break;
        case 2:
            origin.x += 256;
            break;
        case 3:
            origin.z += 256;
            break;
    }
    Chase_Delta(&delta, &origin, (void *)&other->x);
    self->direction = Math_Atan2(delta.x, delta.z);
    if (other->contactFlags & 15) {
        if (Flag(base, 0x100, 0x2D4)) {
            if (base->base.controlKind == 0x29 || IsFrontal(base->base.body.direction, other)) {
                RecordContact(actor, other);
                Golem_AddDashImpact(state);
                other->responseFlags |= 1;
                state->dashHitId = other->collisionId;
            } else {
                struct Player *player;
                if (Coop()) {
                    s32 index;
                    if (other->contactFlags & 1)
                        index = 0;
                    else if (other->contactFlags & 2)
                        index = 1;
                    else if (other->contactFlags & 4)
                        index = 2;
                    else
                        index = 3;
                    player = gPlayers[index];
                } else
                    player = gPlayers[0];
                if (!SceneActorChase_Bits32(&player->statusFlags, 0x20000)) {
                    state->dashMeter = 400;
                }
            }
        } else {
            RecordContact(actor, other);
            Golem_AddDashImpact(state);
        }
    } else
        RecordContact(actor, other);
}

void SceneActorReaction_HandleColliderContact(void *, void *, void *);

void Golem_OnBodyCollision(void *source, void *destination, void *actor)
{
    SceneActorReaction_HandleColliderContact(source, destination, actor);
}

void SceneActorAnimation_SelectDirectionalEntry(struct RoomActor *, s32);

void Golem_UpdateIdleState(struct ChaseActor *actor)
{
    SceneActorControl_TakeFlag(&actor->base.controlEntered);
    SceneActorAnimation_SelectDirectionalEntry(&actor->base, GOLEM_ANIMATION_IDLE);
}

void Golem_UpdateIdle(struct ChaseActor *actor)
{
    SceneActorControl_TakeFlag(&actor->base.controlEntered);
    SceneActorAnimation_SelectDirectionalEntry(&actor->base, GOLEM_ANIMATION_STAND);
}

u32 Route_GetCurrentPointFacing(void *);

static inline u16 GolemTurn_Elapsed(void *sequence)
{
    return ((struct DisplaySequenceState *)sequence)->elapsed;
}

static inline s32 GolemTurn_Half(s32 value)
{
    if (value >= 0)
        return value >> 1;
    return -((-value) >> 1);
}

/* Turn toward the route-facing octant, then restore the waiting controller. */

void Golem_TurnTowardRouteFacing(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    struct SceneActorBody *motion = &actor->base.body;
    u16 *motionFlags;
    u8 prepared = SceneActorReaction_TakePrepared(actor);
    s32 direction, target, delta;

    motionFlags = &actor->base.motionFlags;
    if (prepared) {
        actor->base.body.direction =
            (SceneActorTurn_Cardinal(actor->base.body.direction) << 6) - 0x40;
        direction = SceneActorTurn_Cardinal(actor->base.body.direction);
        if (actor->base.behavior != 6 && !(SceneActorTurn_Flags(motionFlags, 0x480))) {
            target = (((u16)Route_GetCurrentPointFacing(motion->currentRoute) + 0x70) >> 5) & 7;
            actor->base.nextDirection = target;
        } else {
            target = actor->base.nextDirection;
        }
        if (direction == GolemTurn_Half(target)) {
            actor->base.stepDone = 1;
            if (SceneActorTurn_Flags(motionFlags, 0x400)) {
                SceneActorAnimation_SelectDirectionalEntry((void *)actor, GOLEM_ANIMATION_STAND);
                SceneActorChase_SetState(actor, 3, 1, 0);
                SceneActorChase_SetControl(actor, group->turnControl, 0x1B);
            } else {
                SceneActorAnimation_SelectDirectionalEntry((void *)actor, GOLEM_ANIMATION_STAND);
            }
            return;
        }
        switch (direction) {
            case 0:
                if ((u32)(target - 2) <= 3) {
                    SceneActorTurn_SelectAnimation(actor, 2, 1, 0);
                    SceneActorChase_SetActorFlags(actor, 0x10000);
                } else {
                    SceneActorTurn_SelectAnimation(actor, 2, 0, 4);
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
                if ((u32)(target - 1) > 4) {
                    SceneActorTurn_SelectAnimation(actor, 2, 1, 5);
                    SceneActorChase_SetActorFlags(actor, 0x10000);
                } else {
                    SceneActorTurn_SelectAnimation(actor, 2, 2, 4);
                    SceneActorChase_ClearWordFlags(&actor->base.behaviorFlags, 0x10000);
                }
                break;
            case 3:
                if ((u32)target <= 3) {
                    SceneActorTurn_SelectAnimation(actor, 2, 0, 0);
                    SceneActorChase_SetActorFlags(actor, 0x10000);
                } else {
                    SceneActorTurn_SelectAnimation(actor, 2, 1, 1);
                    SceneActorChase_ClearWordFlags(&actor->base.behaviorFlags, 0x10000);
                }
                break;
        }
        actor->base.restart = 0;
    }
    if (GolemTurn_Elapsed(
            &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence) == 0) {
        s32 targetDirection = SceneActorTurn_OctantDirection(actor->base.nextDirection);
        s32 difference = motion->direction - targetDirection;
        if (difference < 0)
            difference = -difference;
        if (difference <= 0x16)
            motion->direction = targetDirection;
        else if (SceneActorTurn_ActorFlags(actor, 0x10000))
            motion->direction += 0x16;
        else
            motion->direction -= 0x16;
    }
    SceneActorTurn_ApplyDuration(actor, motionFlags);
    if (actor->base.restart) {
        s32 current = ((actor->base.body.direction + 0x70) >> 5) & 7;
        delta = actor->base.nextDirection - current;
        if (delta < 0)
            delta = -delta;
        if (delta <= 0) {
            actor->base.stepDone = 1;
            actor->base.body.direction =
                (SceneActorTurn_Cardinal(actor->base.body.direction) << 6) - 0x40;
            SceneActorAnimation_SelectDirectionalEntry((void *)actor, GOLEM_ANIMATION_STAND);
            if (SceneActorTurn_Flags(motionFlags, 0x400)) {
                SceneActorChase_SetState(actor, 3, 1, 0);
                SceneActorChase_SetControl(actor, group->turnControl, 0x1B);
            }
        } else {
            SceneActorChase_SetControl(actor, actor->base.onEntry, 2);
        }
    }
}

extern void ActorShadow_Disable(void *);

void Golem_UpdateRevival(struct ChaseActor *actor);

static inline u8 take6030(u8 *flag, u8 **held)
{
    u32 value = *flag;
    *held = flag;
    if (value) {
        *flag = 0;
        return 1;
    }
    return 0;
}

void Golem_UpdateRevivalReturn(struct ChaseActor *actor, s32 arg, u32 unused)
{
    u32 queued;
    u8 *flag;
    ActorStatus_SetDrawableFlags(actor, 1);
    queued = take6030(&actor->base.controlEntered, &flag);
    if (queued) {
        ActorShadow_Disable(actor->base.shadow);
    } else if (arg > 0x1A) {
        void (*fn)(void);
        u32 code;
        u32 *flags;
        u32 mask;
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, GOLEM_ANIMATION_REFORM);
        fn = Golem_UpdateRevival;
        code = 0xD;
        *flag = 1;
        actor->base.stepDone = queued;
        actor->base.controlKind = code;
        actor->base.target = fn;
        actor->base.controlFrame = queued;
        flags = &actor->base.pendingControlFlags;
        mask = ~1;
        *flags &= mask;
        actor->base.pendingControl = queued;
    } else {
        actor->base.restart = queued;
    }
}

void ActorShadow_Enable(void *);

void Golem_ResetCombatState(struct ChaseActor *actor);

void SceneActorPalette_ClearCompletedTransitions(void);

static inline void Golem_BeginRevival(struct ChaseActor *actor, s16 health)
{
    actor->base.health = health;
    actor->base.colliderA.responseValue = 60;
}

static inline u8 Golem_RevivalAnimationFinished(struct ChaseActor *actor)
{
    return actor->base.restart;
}

void Golem_UpdateRevival(struct ChaseActor *actor)
{
    s32 n;
    if (SceneActorReaction_TakePrepared(actor)) {
        ActorShadow_Enable(actor->base.shadow);
        ActorStatus_ClearDrawableFlags(actor, 1);
        Golem_BeginRevival(actor, 1);
    }
    if (!Golem_RevivalAnimationFinished(actor))
        return;
    Golem_ResetCombatState(actor);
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

s32 Mod(s32, s32);

void SceneActorAttachment_ReplaceResponseSlot(u8 *, s32, s32, u32);

void Golem_UpdateDeath(struct ChaseActor *actor, s32 frame);

void Golem_UpdateDying(struct ChaseActor *actor, s32 frame)
{
    struct SceneActorChaseGroup *group = &actor->group;
    u32 mask;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        u32 test;
        SceneActorAnimation_SelectDirectionalEntry((u8 *)actor, GOLEM_ANIMATION_COLLAPSE);
        test = 2;
        test &= actor->base.motionFlags;
        if (test == 0) {
            test = 1;
            test |= actor->base.motionFlags;
            actor->base.motionFlags = test;
        }
    }
    if (Mod(frame, 60) == 0)
        SceneActorAttachment_ReplaceResponseSlot((u8 *)actor, 2, 0, actor->base.category);
    if ((s16)group->field5C6 <= 0) {
        mask = 0x1000;
        if ((actor->base.statusFlags & mask) == 0)
            SceneActorChase_SetControl(actor, Golem_UpdateDeath, 6);
    }
}

void Golem_UpdateDeath(struct ChaseActor *actor, s32 frame)
{
    if (SceneActorReaction_TakePrepared(actor)) {
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, GOLEM_ANIMATION_REFORM);
        SceneActorChase_ClearBits(&actor->base.motionFlags, 1);
    }
    if (frame == 40)
        SceneActorChase_SetReactionFlags(actor, 0x10);
    if (actor->base.restart && frame > 120)
        actor->base.stepDone = 1;
}

void Golem_HoldWindupPose(struct RoomActor *s)
{
    struct SceneActorControlMotionDrawable *drawable = s->drawable;
    struct DisplaySequenceState *sequence = &drawable->sequence;

    if (SceneActorControl_TakeFlag(&s->controlEntered)) {
        SceneActorAnimation_SelectDirectionalEntry(s, GOLEM_ANIMATION_WINDUP);
        s->restart = 0;
    }
    if (sequence->index == 1)
        sequence->elapsed = 0;
}

void Golem_UpdateRollWindup(struct ChaseActor *actor, s32 frame);

void Golem_BeginRollWindup(struct ChaseActor *actor)
{
    if (SceneActorReaction_TakePrepared(actor)) {
        SceneActorAnimation_SelectDirectionalEntry(actor, GOLEM_ANIMATION_WINDUP);
        Golem_SetMotionFlags(actor, 0x100);
    }
    if (actor->base.restart)
        SceneActorChase_SetControl(actor, Golem_UpdateRollWindup, 0x22);
}

struct RoomActor;

void SceneActorPlacement_PlayVariantEventSound(struct RoomActor *, u32);

static inline u32 Random(void)
{
    gRandomIndex = (gRandomIndex + 1) & 1023;
    return ((u16 *)RANDOM_TABLE_ADDR)[gRandomIndex];
}

static inline s32 WaitTime(struct Golem *context, u32 mask, s32 shift, s32 base)
{
    u32 bits = mask;
    u32 *flags;
    u8 tested;
    u32 masked;
    u32 *clear;
    flags = &context->golemFlags;
    masked = *flags & bits;
    clear = flags;
    tested = Test(masked, ~0);
    if (tested) {
        *clear &= ~mask;
        return 0;
    }
    return ((Random() & 3) << shift) + base;
}

// confidence=low: ramps speed and waits for a species-dependent windup duration.

void Golem_UpdateRollWindup(struct ChaseActor *actor, s32 frame)
{
    struct Golem *body = actor->base.context;
    u8 directionVariant, mirror;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        struct Golem *context = actor->base.context;
        s32 duration;
        switch (actor->base.paletteOffset) {
            case 1:
            case 3:
            case 5:
                duration = WaitTime(context, 0x800, 2, 30);
                break;
            case 0:
                duration = WaitTime(context, 0x800, 4, 50);
                break;
            default:
                duration = 0;
                break;
        }
        body->windupFrames = duration;
    }
    Golem_GetDirectionVariant(actor, &directionVariant, &mirror);
    Golem_SelectAnimation(actor, GOLEM_SEQUENCE_ROLL, directionVariant, Golem_MirrorFlags(mirror));
    Golem_SetMotionFlags(actor, 0x100);
    if (body->speed <= 0x17F)
        body->speed += 16;
    actor->base.animationDurationScale = 0x40 >> (body->speed >> 7);
    Golem_ApplyDuration(actor);
    if (frame > body->windupFrames) {
        actor->base.stepDone = 1;
        SceneActorPlacement_PlayVariantEventSound((void *)actor, 4);
    }
}

// confidence=low: neighboring Golem controls establish the state role.

// confidence=low: return-home behaviors use this control while moving to a cell center.

void Golem_UpdateRolling(struct ChaseActor *actor, u32 frame)
{
    struct Golem *body = actor->base.context;
    struct SceneActorBody *motion = &actor->base.body;
    u8 directionVariant, mirror;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered))
        actor->base.restart = 0;
    Golem_SetMotionFlags(actor, 0x100);
    Golem_GetDirectionVariant(actor, &directionVariant, &mirror);
    Golem_SelectAnimation(actor, GOLEM_SEQUENCE_ROLL, directionVariant, Golem_MirrorFlags(mirror));
    actor->base.animationDurationScale = 0x40 >> (body->speed >> 7);
    Golem_ApplyDuration(actor);
    if (!(frame & 3)) {
        struct ContactPosition velocity, size;
        velocity.x = -motion->motion.x;
        velocity.y = 0;
        velocity.z = -motion->motion.z;
        size.x = 32;
        size.y = 0;
        size.z = 32;
        SceneParticleBurst_CreateWithPause(&motion->position, &velocity, &size, 1, 3, 4);
    }
}

// confidence=low: existing Golem state interpretation retained.

// confidence=low: neighboring Golem controls establish the state role.

#define A(a) ((struct RoomActor *)(a))

// confidence=low: charge and slide behaviors install this completion control.

void Golem_UpdateRollStop(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        u8 directionVariant, mirror;
        Golem_GetDirectionVariant(actor, &directionVariant, &mirror);
        Golem_SelectAnimation(actor, GOLEM_SEQUENCE_STOP, directionVariant, mirror | 4);
        actor->base.restart = 0;
    }
    if (actor->base.restart) {
        u16 *field = &actor->base.motionFlags;
        u32 mask = ~0x100;
        mask &= *field;
        *field = mask;
        actor->base.stepDone = 1;
    }
}

/* Decelerate, approach the current cell center, then restore route motion. */

void Golem_UpdateTurnStop(struct ChaseActor *actor)
{
    struct Golem *context = actor->base.context;
    struct SceneActorBody *body = &actor->base.body;
    u8 directionVariant, mirror;
    u32 angle;
    u32 quadrant;
    struct ContactPackedVector step;
    union SceneActorRegistryPackedPosition candidate;
    s32 cell;
    if (SceneActorReaction_TakePrepared(actor)) {
        actor->base.stepDone = 0;
        actor->base.restart = 0;
        context->stopPhase = 0;
        angle = (context->previousHeading + 0x60) >> 6;
        quadrant = 3;
        quadrant &= angle;
        context->facingQuadrant = quadrant;
        context->rollTarget = body->position;
        Golem_CenterPositionInCell(&context->rollTarget);
    }
    Golem_SetMotionFlags(actor, 0x100);
    Golem_GetDirectionVariant(actor, &directionVariant, &mirror);
    Golem_SelectAnimation(actor, GOLEM_SEQUENCE_ROLL, directionVariant, Golem_MirrorFlags(mirror));
    if (context->stopPhase == 0) {
        context->speed -= 0x28;
        if (context->speed < 0) {
            context->stopPhase = 1;
            context->speed = 0;
            return;
        }
        step.x =
            (context->speed * gSineTable[(context->slideDirection + 0x40) & 0xFF]) >>
            16;
        step.z = (context->speed * gSineTable[context->slideDirection]) >> 16;
        candidate.position = actor->base.body.position;
        candidate.packed.x += step.x;
        candidate.packed.z += step.z;
        cell = SceneActorTerrain_GetCellIndex(&candidate.position);
        if (actor->base.terrainCell != cell) {
            context->speed = 0;
            context->stopPhase = 1;
        } else {
            actor->base.body.motion.x += step.x;
            actor->base.body.motion.z += step.z;
        }
    } else if (context->stopPhase == 1) {
        struct ContactPosition delta, center;
        SceneActorTerrain_GetCenter(actor->base.terrainCell, &center);
        SceneActorTerrain_Subtract(&delta, &center, &actor->base.body.position);
        switch (context->slideDirection >> 6) {
            case 0:
            case 2:
                delta.z = 0;
                if (delta.x > 8)
                    body->motion.x = 8;
                else if (delta.x < -8)
                    body->motion.x = -8;
                else
                    body->motion.x = delta.x;
                break;
            case 1:
            case 3:
                delta.x = 0;
                if (delta.z > 8)
                    body->motion.z = 8;
                else if (delta.z < -8)
                    body->motion.z = -8;
                else
                    body->motion.z = delta.z;
                break;
        }
        if (delta.x + delta.z == 0) {
            context->stopPhase = 2;
            context->settleFrames = 0;
            return;
        }
    } else {
        if (++context->settleFrames > 15) {
            context->rollTarget = context->targetDestination;
            Golem_AlignRollTarget(context);
            context->previousHeading = context->rollHeading;
            actor->base.body.direction = context->rollHeading;
            actor->base.stepDone = 1;
            context->settleFrames = 0;
            context->speed = 0;
            return;
        }
    }
    actor->base.animationDurationScale = 0x40 >> (context->settleSpeed >> 7);
    Golem_ApplyDuration(actor);
}

static inline s32 Scale8(s16 n)
{
    return n >= 0 ? n >> 8 : -((-n) >> 8);
}

/* Charge windup: reset the pending-hit count, emit dust, and ramp the stored speed. */

// confidence=low: charge controls 080CDF14 and 080CEDF0 install this preparatory state.

void Golem_UpdateDashWindup(struct ChaseActor *actor, u32 frame)
{
    struct Golem *context = actor->base.context;
    struct SceneActorBody *body = &actor->base.body;
    u8 directionVariant, mirror;
    u32 mask;
    if (SceneActorReaction_TakePrepared(actor)) {
        actor->base.restart = 0;
        context->dashHitId = 0;
    }
    Golem_GetDirectionVariant(actor, &directionVariant, &mirror);
    Golem_SelectAnimation(actor, GOLEM_SEQUENCE_ROLL, directionVariant, Golem_MirrorFlags(mirror));
    mask = 0x20;
    mask |= actor->base.reactionFlags;
    actor->base.reactionFlags = mask;
    Golem_SetMotionFlags(actor, 0x100);
    if ((frame & 3) == 0) {
        struct ContactPosition velocity, size;
        u32 direction, count;
        direction = Random_NextSample() & 0xFF;
        velocity.x = Scale8(gSineTable[(direction + 0x40) & 0xFF]);
        velocity.y = 0;
        velocity.z = Scale8(gSineTable[(direction + 0x40) & 0xFF]);
        size.x = 48;
        size.y = 0;
        size.z = 48;
        count = (Random_NextSample() & 1) + 2;
        SceneParticleBurst_CreateWithPause(&body->position, &velocity, &size, 2, count, 4);
    }
    if (context->speed <= 383)
        context->speed += 16;
    actor->base.animationDurationScale = 0x40 >> (context->speed >> 7);
    Golem_ApplyDuration(actor);
}

u32 ActorMode_SelectOddStateVariant(struct ChaseActor *);

void ImpactParticleGroup_SpawnBouncing(u32, u32, struct SceneExtent *, struct SceneExtent *,
                                       struct SceneExtent *, u32, u32);

static inline s32 GolemSlide_Quarter(s16 value)
{
    if (value >= 0)
        return value >> 2;
    return -((-value) >> 2);
}

static inline void GolemSlide_ClearColliderFlags(struct ContactCollider *collider, u16 bits)
{
    u32 mask = ~bits;
    collider->flags = mask & collider->flags;
}

static inline void GolemSlide_SetDelay(struct ChaseActor *actor, u16 delay)
{
    actor->base.attachmentTimer = delay;
}

void Golem_UpdateDash(struct ChaseActor *actor, u32 frame)
{
    struct Golem *context = actor->base.context;
    struct SceneActorChaseGroup *group = &actor->group;
    struct SceneActorBody *body = &actor->base.body;
    if (SceneActorReaction_TakePrepared(actor))
        SceneActorPlacement_PlayVariantEventSound((void *)actor, 4);
    SceneActorAnimation_SelectDirectionalEntry((void *)actor, GOLEM_ANIMATION_DASH);
    SceneActorChase_SetReactionFlags(actor, 0x20);
    SceneActorChase_SetMotionFlags(actor, 0x100);
    SceneActorChase_SetActorFlags(actor, 0x2000);
    actor->base.body.motion.x +=
        (context->speed * gSineTable[(body->direction + 64) & 255]) >> 16;
    actor->base.body.motion.z += (context->speed * gSineTable[body->direction]) >> 16;
    if ((frame & 3) == 0) {
        struct ContactPosition velocity, spread;
        velocity.x = -body->motion.x;
        velocity.y = 0;
        velocity.z = -body->motion.z;
        spread.x = 32;
        spread.y = 0;
        spread.z = 32;
        SceneParticleBurst_CreateWithPause(&body->position, &velocity, &spread, 1, 3, 4);
    }
    if (actor->base.movementProbe[0] & 1) {
        struct SceneExtent velocity, spread;
        context->shakeStrength = 30;
        context->shakeTimer = 20;
        velocity.x = GolemSlide_Quarter(body->motion.z);
        velocity.y = Random_NextSample() & 7;
        velocity.z = GolemSlide_Quarter(body->motion.x);
        spread.x = (Random_NextSample() & 3) + 15;
        spread.y = (Random_NextSample() & 7) + 15;
        spread.z = (Random_NextSample() & 3) + 15;
        ImpactParticleGroup_SpawnBouncing(((Random_NextSample() & 3) + 4),
                                          ActorMode_SelectOddStateVariant(actor),
                                          (void *)&body->position, &velocity, &spread, 45, 31);
        SceneActorPlacement_PlayVariantEventSound((void *)actor, 5);
        if (context->dashHitId) {
            actor->base.stepDone = 1;
        } else {
            GolemSlide_SetDelay(actor, 180);
            MonsterInit_SetStatusFlags(actor, 1);
            SceneActorChase_SetState(actor, 3, 0, 0);
            SceneActorChase_SetControl(actor, group->contactControl, 7);
            GolemSlide_ClearColliderFlags(&actor->base.colliderA, 0x100);
        }
    }
}

// confidence=low: neighboring Golem controls establish the state role.

/* Decelerate recoil, converge on the saved position, then signal completion. */

// confidence=low: inferred from the three movement phases and neighboring Golem controls.

void Golem_UpdateRecoil(struct ChaseActor *actor)
{
    struct Golem *context = actor->base.context;
    struct SceneActorBody *motion = &actor->base.body;
    u32 angle;
    u32 quadrant;
    u8 directionVariant, mirror;

    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        actor->base.restart = 0;
        context->stopPhase = 0;
        angle = (context->rollHeading + 0x60) >> 6;
        quadrant = 3;
        quadrant &= angle;
        context->facingQuadrant = quadrant;
        context->rollTarget = motion->position;
        Golem_CenterPositionInCell(&context->rollTarget);
    }
    Golem_SetMotionFlags(actor, 0x100);
    SceneActorChase_SetActorFlags(actor, 0x2000);
    Golem_GetDirectionVariant(actor, &directionVariant, &mirror);
    Golem_SelectAnimation(actor, GOLEM_SEQUENCE_ROLL, directionVariant, Golem_MirrorFlags(mirror));
    if (context->stopPhase == 0) {
        switch (actor->base.paletteOffset) {
            case 1:
            case 3:
            case 5:
                context->speed -= 0xC0;
                break;
            case 0:
                context->speed -= 0x40;
                break;
            default:
                context->speed -= 0x80;
                break;
        }
        if (context->speed < 0) {
            context->stopPhase = 1;
            context->speed = 0;
            return;
        }
        actor->base.body.motion.x +=
            (context->speed * gSineTable[(context->rollHeading + 0x40) & 0xFF]) >>
            16;
        actor->base.body.motion.z +=
            (context->speed * gSineTable[context->rollHeading]) >> 16;
    } else if (context->stopPhase == 1) {
        struct ContactPosition delta;
        Chase_Delta(&delta, &motion->position, &context->rollTarget);
        switch (context->slideDirection >> 6) {
            case 0:
            case 2:
                delta.z = 0;
                if (delta.x > 8)
                    motion->motion.x = 8;
                else if (delta.x < -8)
                    motion->motion.x = -8;
                else
                    motion->motion.x = delta.x;
                break;
            case 1:
            case 3:
                delta.x = 0;
                if (delta.z > 8)
                    motion->motion.z = 8;
                else if (delta.z < -8)
                    motion->motion.z = -8;
                else
                    motion->motion.z = delta.z;
                break;
        }
        if (delta.x + delta.z == 0) {
            context->stopPhase = 2;
            context->settleFrames = 0;
            return;
        }
    } else {
        if (++context->settleFrames > 7) {
            actor->base.stepDone = 1;
            context->settleFrames = 0;
            context->speed = 0;
            return;
        }
    }
    actor->base.animationDurationScale = 0x40 >> (context->settleSpeed >> 7);
    Golem_ApplyDuration(actor);
}

/* Golem_UpdateSlideToStop: on entry plays sequence 8 facing the context direction (+0x691); slides along the dominant axis of that direction at the context speed (+0x682), decaying it by 0x10 per frame, and flags completion (+0x2B0) 12 frames after it stops (provisional name) */

u16 gGolemMirrorFlags[] = {0, 4};

void Golem_UpdateSlideToStop(struct ChaseActor *actor)
{
    struct Golem *context = actor->base.context;
    struct SceneActorBody *body = &actor->base.body;
    s32 dx, dz;

    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        u8 *direction = &actor->base.body.direction;
        u8 saved = *direction;
        u8 directionVariant, mirror;
        u8 *mirrorPointer;
        u8 *variantPointer;
        u32 flags, variant, selection;
        u8 *variantReload;
        u32 force;
        u8 *restart;

        *direction = context->slideDirection;
        variantPointer = &directionVariant;
        {
            u8 *mirrorAddress = &mirror;
            s32 quadrant = (((s32)*direction + 0x60) >> 6) & 3;
            mirrorPointer = mirrorAddress;
            if (quadrant > 1) {
                *mirrorPointer = 1;
                *variantPointer = 3 - quadrant;
            } else {
                *mirrorPointer = 0;
                *variantPointer = quadrant;
            }
        }
        *(&actor->base.body.direction) = saved;
        variantReload = &directionVariant;
        {
            u32 mirrorValue = *mirrorPointer;
            flags = gGolemMirrorFlags[mirrorValue];
            selection = GOLEM_SEQUENCE_ROLL;
            variant = *variantReload;
            flags |= mirrorValue;
        }
        if (flags & 0x10) {
            force = 0x10;
            flags &= ~0x10;
        } else {
            force = 0;
        }
        if (!actor->base.drawableKind) {
            struct SceneActorAnimationSequenceDrawable *drawable;
            actor->base.animationIndex = selection;
            drawable = actor->base.drawable;
            Anim_SetSequence(&drawable->sequence, (void *)drawable->resource, (u16)selection,
                             (u8)variant, (u8)flags);
            restart = &actor->base.restart;
        } else {
            struct AnimSprite *tile =
                &((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile;
            u8 *savedSelection;

            selection += variant;
            savedSelection = &actor->base.animationIndex;
            restart = &actor->base.restart;
            if (!force && *savedSelection == selection && !*restart) {
                if ((flags == 1) && (tile->flags & 4)) {
                    goto done;
                }
                if ((flags == 0) && (!(tile->flags & 4))) {
                    goto done;
                }
            }
            *savedSelection = selection;
            {
                u32 mode;
                if (flags & 4) {
                    mode = 6;
                } else {
                    mode = 4;
                }
                Anim_SetKeyframes(
                    &((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile,
                    actor->base.drawable, (u16)selection, 2, (u16)mode);
                flags &= 1;
                if (flags) {
                    tile->flags |= 4;
                } else {
                    tile->flags &= ~4;
                }
            }
        }
        *restart = 0;
    done:
        actor->base.restart = 0;
        context->settleFrames = 0;
    }
    Golem_SetMotionFlags(actor, 0x100);
    SceneActorChase_SetActorFlags(actor, 0x2000);
    dx = Chase_Scale16(gSineTable[(context->slideDirection + 0x40) & 0xFF] *
                       context->speed);
    dz = Chase_Scale16(gSineTable[context->slideDirection] * context->speed);
    if (((dx < 0) ? (-dx) : (dx)) < ((dz < 0) ? (-dz) : (dz))) {
        body->motion.z = dz;
    } else {
        body->motion.x = dx;
    }
    if (context->speed <= 0) {
        context->speed = 0;
        if (++context->settleFrames > 11) {
            actor->base.stepDone = 1;
            context->speed = 0;
        }
    } else {
        context->speed -= 0x10;
    }
}

/* Sibling of Bat_ResumeSavedTarget (Bat_ResumeSavedTarget): after 60 frames it either resumes group
 * +0x48 (kind 0x1A, flag 0x80 set) or goes idle (kind 0x10) and routes to group +0x58;
 * before that it rewinds a mode-2 animation. */

void SceneActor_FacePositionXZ(void *, s32, s32);

void Golem_SetReachableDestination(struct ChaseActor *actor,
                                             struct ContactPosition *destination);

void Golem_ResumeSavedTarget(struct ChaseActor *actor, s32 frame)
{
    struct SceneActorChaseGroup *group = &actor->group;
    struct SceneActorControlMotionDrawable *drawable = actor->base.drawable;
    struct DisplaySequenceState *sequence = &drawable->sequence;
    if (SceneActorReaction_TakePrepared(actor)) {
        SceneActorAnimation_SelectDirectionalEntry((void *)actor, GOLEM_ANIMATION_STAND);
        actor->base.restart = 0;
    }
    if (frame > 60) {
        if (!actor->base.restart)
            return;
        actor->base.stepDone = 1;
        if (SceneActorChase_QueryMotionFlags(actor, 0x80)) {
            SceneActor_FacePositionXZ(&actor->base.body.id,
                                      ((struct ChaseRouteProbe *)group->route)->destination.x,
                                      ((struct ChaseRouteProbe *)group->route)->destination.z);
            SceneActorAnimation_SelectDirectionalEntry((void *)actor, GOLEM_ANIMATION_STAND);
            SceneActorChase_SetControl(actor, group->common.gate.control, 0x1A);
            SceneActorChase_SelectState(actor, 0, 0, 12);
            SceneActorChase_ResetStateEntry(actor);
            SceneActorChase_GroupSetFlags(group, 4);
            actor->base.animationDurationScale = 0x20;
        } else {
            SceneActor_FacePositionXZ(&actor->base.body.id,
                                      ((struct ChaseRouteProbe *)group->route)->destination.x,
                                      ((struct ChaseRouteProbe *)group->route)->destination.z);
            SceneActorAnimation_SelectDirectionalEntry((void *)actor, GOLEM_ANIMATION_STAND);
            SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0x10);
            SceneActorChase_SelectState(actor, 0, 2, GOLEM_BEHAVIOR_BEGIN_ROLL);
            SceneActorChase_ResetStateEntry(actor);

            actor->base.behaviorFlags |= 16;
            Golem_SetReachableDestination(actor, &group->common.control.targetPosition);
        }
    } else {
        if (sequence->index == 2) {
            u16 elapsed = sequence->elapsed;
            u8 duration = sequence->duration;
            if (elapsed == (duration != 0) && duration != 1)
                sequence->elapsed = 0;
        }
    }
}

static inline void Golem_SnapDelayedRoute(struct ContactPosition *position,
                                          struct SceneActorRegistryRoute *route)
{
    position->x = route->point->x;
    position->z = route->point->z;
    position->y = SceneActorChase_HeightAt(SceneActorChase_CellAt(position), position);
}

static inline void Golem_BeginDelayedTurn(void *obj, u32 saved, const u16 *randomSamples)
{
    struct ChaseActor *actor = obj;
    struct SceneActorChaseGroup *group = &actor->group;
    if (!SceneActorChase_MotionFlags(actor, 0x400) &&
        !SceneActorChase_TestField((u16 *)&group->common.gate.flags, 4)) {
        group->turn.direction =
            SceneActorChase_RandomDirectionExcept(actor->base.body.direction, randomSamples);
        SceneActorChase_SaveControl(&group->response.saved, actor);
        group->turn.savedDirection = saved;
        SceneActorChase_SetControl(actor, group->turnControl, 0x1B);
        SceneActorChase_SetState(actor, 3, 1, 0);
        group->turn.turnsRemaining = 6;
    }
}

/* A successful cell-center reroute returns one. Other paths leave the
 * caller to try the separate partner-position route. */

static inline u8 Golem_ArriveAfterDelay(void *obj)
{
    struct ContactPosition target;
    struct ChaseActor *actor = obj;
    struct SceneActorChaseGroup *group = SceneActorChase_GroupOf(obj);
    struct SceneActorChaseTracking *tracking = &actor->base.tracking;
    s32 cell, player;
    const u16 *randomSamples = gRandomTable;
    void **callback;
    Golem_SnapDelayedRoute(group->destination, &group->homeRoute);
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
    SceneActorChase_ClearFlagComponent((void *)&group->common.gate.flags, 4);
    if (SceneActorChase_MotionFlags(actor, 0x80)) {
        SceneActorChase_SetControl(actor, group->common.gate.control, 0x1A);
        SceneActorChase_SetBehavior(actor, 12);
    } else {
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        SceneActorChase_SetBehavior(actor, 5);
        Golem_SnapDelayedRoute(group->destination, &group->homeRoute);
        (group->destination)->y = SceneActorChase_HeightAt(
            SceneActorChase_CellAt(group->destination), group->destination);
        (group->destination)->pad = 0;
    }
    {
        u8 saved = actor->base.body.direction;
        Golem_BeginDelayedTurn(obj, saved, randomSamples);
    }
    SceneActorTerrain_RequestRetreatRoute(obj);
    actor->base.animationDurationScale = 0x20;
    return 0;
reroute: {
    SceneActorChase_CellCenter(cell, &target);
    if (SceneActorChase_TryRoute(obj, group->route, &actor->base.body.position, &target))
        goto success;
}
    callback = &group->fallback;
invoke:
    Callback_InvokeActor(actor, *callback);
    return 0;
success:
    return 1;
}

void Golem_UpdateReactionRecovery(struct ChaseActor *actor, s32 frame)
{
    struct DisplaySequenceState *sequence =
        &((struct SceneActorControlMotionDrawable *)actor->base.drawable)->sequence;
    struct SceneActorChaseGroup *group = SceneActorChase_GroupOf(actor);
    if (SceneActorReaction_TakePrepared(actor))
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, GOLEM_ANIMATION_HIT);
    SceneActorChase_SetReactionFlags(actor, 0x10);
    if (frame <= 19 && !DisplaySequence_GetIndex(sequence)) {
        u16 elapsed = sequence->elapsed;
        u16 firstTick = sequence->duration ? 1 : 0;
        if (elapsed == firstTick && sequence->duration != 1)
            sequence->elapsed = 0;
    }
    if (!actor->base.restart)
        return;
    actor->base.stepDone = 1;
    SceneActorAnimation_SelectDirectionalEntry(&actor->base, GOLEM_ANIMATION_STAND);
    SceneActorChase_SetState(actor, 3, 1, 0);
    SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAfterDelay, 14);
    if (SceneActorChase_MotionFlags(actor, 0x80)) {
        if (Golem_ArriveAfterDelay(actor))
            SceneActorDelay_Prepare(&group->response, group->common.gate.control, 12, 30);
    } else {
        SceneActorDelay_Prepare(&group->response, actor->base.onAlternateEntry, 7, 40);
        SceneActorChase_SetActorFlags(actor, 0x10);
        actor->base.animationDurationScale = 64;
        Golem_SnapDelayedRoute(group->destination, &group->homeRoute);
        if (!SceneActorChase_TryRoute(actor, group->route, &actor->base.body.position,
                                      group->destination)) {
            SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0);
            SceneActorChase_SetState(actor, 3, 0, 0);
        } else
            group->destination->pad = 1;
    }
}

// confidence=low: existing Golem state interpretation retained.

// confidence=low: Golem initialization installs this displacement recovery callback.

/* The Golem's chase step looks cells up from scalar axes, reads the map width at full width and
 * saves the control directly; otherwise it is SceneActorChase_Arrive. */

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

static inline s32 Golem_MapWidth(struct EngineMap *map)
{
    return ((struct SceneActorChaseTerrainGrid *)map->cells)->width;
}

static inline void Golem_CellCenter(s32 cell, struct ContactPosition *position)
{
    s32 x = Mod(cell, Golem_MapWidth(SceneActorChase_CurrentMap()));
    s32 z = Div(cell, Golem_MapWidth(SceneActorChase_CurrentMap()));
    position->x = SceneActorChase_CellCenterCoordinate(x);
    {
        u32 attributes = SceneActorChase_CellProperties(cell)->attributes;
        u32 height = 15;
        height &= attributes;
        position->y = SceneActorChase_TerrainLevelHeight(height);
    }
    position->z = SceneActorChase_CellCenterCoordinate(z);
}

static inline void Golem_SaveControl(struct SceneActorChaseSavedControl *packet, void *object)
{
    struct ChaseActor *actor = object;
    packet->control = actor->base.target;
    packet->kind = actor->base.controlKind;
    packet->state = actor->base.state;
    packet->phase = actor->base.phase;
    packet->behavior = actor->base.behavior;
}

static inline void Golem_BeginTurn(void *obj, u32 saved, const u16 *randomSamples)
{
    struct ChaseActor *actor = obj;
    struct SceneActorChaseGroup *group = SceneActorChase_GroupOf(obj);
    if (!SceneActorChase_MotionFlags(actor, 0x400) &&
        !SceneActorChase_TestField((u16 *)&group->common.gate.flags, 4)) {
        group->turn.direction =
            SceneActorChase_RandomDirectionExcept(actor->base.body.direction, randomSamples);
        Golem_SaveControl(&group->response.saved, actor);
        group->turn.savedDirection = saved;
        SceneActorChase_SetControl(actor, group->turnControl, 0x1B);
        SceneActorChase_SetState(actor, 3, 1, 0);
        group->turn.turnsRemaining = 6;
    }
}

/* A successful cell-center reroute returns one. Other paths leave the
 * caller to try the separate partner-position route. */

static inline u8 Golem_Arrive(void *obj)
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
        return 0;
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
        Golem_BeginTurn(obj, saved, randomSamples);
    }
    SceneActorTerrain_RequestRetreatRoute(obj);
    actor->base.animationDurationScale = 0x20;
    return 0;
reroute: {
    Golem_CellCenter(cell, &target);
    if (SceneActorChase_TryRoute(obj, group->route, &actor->base.body.position, &target))
        goto success;
}
    callback = &group->fallback;
invoke:
    Callback_InvokeActor(actor, *callback);
    return 0;
success:
    return 1;
}

static inline s32 Golem_ReadDesiredX(const struct ChaseActor *a)
{
    return a->base.reactionStart.x;
}

static inline s32 Golem_ReadDesiredZ(const struct ChaseActor *a)
{
    return a->base.reactionStart.z;
}

static inline s32 Golem_ScaleMagnitude(s32 value, u32 shift)
{
    return value >> shift;
}

static inline s32 Golem_QuarterDisplacement(const s32 *value)
{
    if (*value >= 0)
        return Golem_ScaleMagnitude(*value, 2);
    return -Golem_ScaleMagnitude(-*value, 2);
}

static inline u8 Golem_DisplacementStopped(s32 x, s32 z)
{
    if (!x && !z)
        return 1;
    return 0;
}

static inline s32 Golem_ReadDisplacementAxis(s32 desired, s16 *current, s16 **field)
{
    s32 difference = desired - *current;
    *field = current;
    return Golem_QuarterDisplacement(&difference);
}

static inline s32 Golem_ClampAxis(s32 value, s32 limit)
{
    if (value > limit)
        return limit;
    if (value < -limit)
        return -limit;
    return value;
}

/* Ease the displacement toward the saved reaction position; true once both axes are still. */

static inline u8 Golem_Drift(struct ChaseActor *actor)
{
    s16 *x, *z;
    s32 dx, dz;
    if (SceneActorReaction_TakePrepared(actor)) {
        u16 *flags;
        u32 mask;
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, GOLEM_ANIMATION_HIT);
        if (actor->base.hitAttributes & 0x400)
            Sound_PlaySong(0x18B);
        mask = 0x20;
        flags = &actor->base.motionFlags;
        mask |= *flags;
        mask &= ~0x100;
        *flags = mask;
    }
    MonsterInit_SetStatusFlags(actor, 0x10000);
    dx = Golem_ReadDisplacementAxis(Golem_ReadDesiredX(actor), &actor->base.reactionEnd.x, &x);
    dz = Golem_ReadDisplacementAxis(Golem_ReadDesiredZ(actor), &actor->base.reactionEnd.z, &z);
    dx = Golem_ClampAxis(dx, 200);
    dz = Golem_ClampAxis(dz, 200);
    actor->base.body.motion.x += dx;
    actor->base.body.motion.z += dz;
    *x += dx;
    *z += dz;
    return Golem_DisplacementStopped(dx, dz);
}

/* Converge on the saved motion target; once at rest either hand control to the
 * contact callback, or (flag 0x80) chase the player / walk the route (tentative). */

void Golem_ResumeBehaviorAfterDisplacement(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    if (Golem_Drift(actor) && actor->base.restart) {
        actor->base.stepDone = 1;
        SceneActorChase_ClearMotionFlagComponent(actor, 0x20);
        if (actor->base.hitReactionFlags & 0x80000) {
            SceneActorChase_SetControl(actor, group->contactControl, 7);
            SceneActorChase_SetState(actor, 3, 0, 0);
            return;
        }
        if (SceneActorChase_MotionFlags(actor, 0x80)) {
            actor->base.behaviorFlags |= 0x80;
            SceneActorChase_SetFlagComponent(
                (struct SceneActorChaseFlags16 *)&group->common.gate.flags, 4);
            SceneActorChase_TrackPlayer(actor);
            if (!Golem_Arrive(actor)) {
                if (!SceneActorChase_TryRoute(actor, group->route, &actor->base.body.position,
                                              &actor->base.tracking.target->position)) {
                    Callback_InvokeActor(actor, group->fallback);
                    return;
                }
            }
            SceneActorChase_SetControl(actor, group->common.gate.control, 0x1A);
            SceneActorChase_SetState(actor, 0, 0, 12);
        } else {
            SceneActorChase_TrackPlayer(actor);
            SceneActorChase_SetActorFlags(actor, 0x90);
            group->destination->pad = 0;
            if (!Golem_Arrive(actor)) {
                if (!SceneActorChase_TryRoute(actor, group->route, &actor->base.body.position,
                                              &actor->base.tracking.target->position)) {
                    Callback_InvokeActor(actor, group->fallback);
                    return;
                }
            }
            SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
            SceneActorChase_SetState(actor, 0, 0, 7);
            actor->base.animationDurationScale = 0x20;
        }
    } else {
        SceneActorChase_SetActorFlags(actor, 0x2000);
    }
}
