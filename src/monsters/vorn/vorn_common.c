// Vorn: the original voncom.c (its __FILE__ string names it).
#include "scene/actor/scene_actor_drawable_flags.h"
#include "player/target_registry/target_registration.h"
#include "scene/collision/scene_actor_restoration.h"
#include "scene/motion/scene_actor_turn.h"
#include "scene/terrain/terrain_sampling.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "global.h"
#include "scene/motion/scene_actor_availability.h"
#include "scene/motion/scene_actor_chase.h"
#include "scene/motion/scene_actor_chase_reaction.h"
#include "scene/actor/scene_actor_reaction.h"
#include "scene/collision/scene_actor_delayed_response.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "debug.h"
#include "scene/actor/scene_actor_reset.h"
#include "monsters/vorn/vorn.h"
#include "scene/directional_script_args.h"
#include "engine/engine.h"
#include "scene/actor/scene_actor_behavior.h"
#include "scene/actor/scene_actor_registry.h"
#include "script/script_utility.h"
#include "player/player.h"
#include "engine/ram.h"
#include "scene/motion/route_sprite_actor.h"
#include "scene/motion/scene_actor_route.h"
#include "scene/motion/scene_actor_terrain.h"
#include "scene/collision/scene_actor_collision.h"
#include "engine/engine_globals.h"
#include "engine/math/rotation_phase.h"
#include "engine/math/scene_vec.h"
#include "scene/collision/scene_actor_contact_response.h"
#include "scene/actor/scene_actor_placement.h"
#include "scene/collision/scene_body_api.h"
#include "engine/video/render.h"
#include "engine/video/display_sequence_inline.h"
#include "monsters/scene_actor_init_primitives.h"
#include "monsters/scene_actor_init_group.h"
#include "scene/actor/scene_actor_init_dispatch.h"
#include "monsters/scene_actor_init_graphics.h"
#include "scene/motion/scene_actor_turn.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "objects/hazards/falling_objects.h"
#include "monsters/ghoul_disc.h"
#include "monsters/vorn/vorn_ai.h"

u8 SceneActor_DispatchContextAction(struct Vorn *, u32);

static inline u8 HasFlag(u32 value, u32 mask)
{
    mask &= value;
    if (mask)
        return 1;
    return 0;
}

// The u16 parameter here and the u8 mask of MotionFlag lengthen the actor pointer's life by a

// few insns before combine, enough that `active` (8 refs) outranks it for r4.

static inline u8 ShouldReact(struct Vorn *ctx, u16 value)
{
    if (HasFlag(value, 1))
        return 1;
    if (ctx->stolenSlot >= 0)
        return 1;
    return 0;
}

static inline u8 MotionFlag(struct SceneActorReactionMotion *m, u8 mask)
{
    if (m->flags & mask)
        return 1;
    return 0;
}

static inline void SetMotion_SelectReactionControl(struct SceneActorReactionMotion *m, u8 mask)
{
    m->flags = mask | m->flags;
}

// confidence=low: selects a response script or idle control from context state.

static inline void MarkReactionMotion(struct SceneActorReactionMotion *m)
{
    u8 mask = 8;
    m->flags = mask | m->flags;
}

void Vorn_SelectReactionControl(struct ChaseActor *actor)
{
    struct Vorn *context = actor->base.context;
    u16 *flags = &context->runFlags;
    u32 value = ~VORN_RUN_UPHILL;
    value &= *flags;
    *flags = value;
    if (ShouldReact(context, value)) {
        Vorn_BeginFleeWithItem(actor, 1, "voncom.c", 0x279);
        MarkReactionMotion((void *)&actor->base.tracking.target);
        {
            u32 mask = 0x80;
            actor->base.behaviorFlags = mask | actor->base.behaviorFlags;
        }
    } else {
        u32 active = MotionFlag((void *)&actor->base.tracking.target, 8);
        if (active)
            SceneActor_DispatchContextAction(context, 0);
        else {
            Chase_SetState(actor, active, 1, active);
            SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
        }
        SetMotion_SelectReactionControl((void *)&actor->base.tracking.target, 8);
    }
}

// confidence=low: route role inferred from callers and terrain/path tests.

static inline u32 CellHeight(struct ContactPosition *position, u32 cell)
{
    u32 shape, height;
    u8 *data = TerrainModifiers_FindCellOverride(cell, 1);
    if (data)
        data += 4;
    else {
        struct EngineMap *map = gTerrainMap;
        u32 offset = cell * 4 + 12;
        data = map->cells + offset;
    }
    shape = *data >> 4;
    height = (*data & 15) << 8;
    if (shape == 1)
        goto slopeZ;
    if (shape == 2)
        goto slopeX;
    goto done;
slopeZ:
    height -= *((u8 *)position + 4);
    goto done;
slopeX:
    height -= *(u8 *)position;
done:
    return height;
}

static inline u8 TryRoute(struct Vorn *actor, void *route, struct ContactPosition *position,
                          struct ContactPosition *target)
{
    s32 result = Nav_IsPositionInMesh(route, position, target);
    if (!result) {
        Chase_ClearBits(&actor->chase.base.motionFlags, 0x200);
        return 0;
    }
    result = Terrain_ApplyBlocked(route, position, target);
    if (result) {
        if (result != 2)
            Memory_Clear(&actor->chase.base.body.motion, 8);
        return 1;
    }
    Chase_ClearBits(&actor->chase.base.motionFlags, 0x200);
    return 0;
}

// confidence=low: routes toward the current target after a reaction.

static inline u8 TestContext_BeginTargetPursuit(struct Vorn *p, u32 mask)
{
    if (p->runFlags & mask)
        return 1;
    return 0;
}

static inline u8 NeedsResponse(struct Vorn *p)
{
    if (TestContext_BeginTargetPursuit(p, VORN_RUN_WITH_ITEM) || p->stolenSlot >= 0)
        return 1;
    return 0;
}

void Vorn_BeginTargetPursuit(struct Vorn *actor)
{
    struct SceneActorChaseGroup *group;
    struct ContactPosition *dest;
    struct SceneActorRegistryRoute *point;
    Chase_ClearBits(&((struct Vorn *)actor->chase.base.context)->runFlags, VORN_RUN_UPHILL);
    if (NeedsResponse(actor->chase.base.context)) {
        Vorn_BeginFleeWithItem(actor, 1, "voncom.c", 0x29a);
        return;
    }
    if (SceneActorContact_MotionFlags(&actor->chase, 0x100))
        return;
    group = &actor->chase.group;
    if (TestContext_BeginTargetPursuit(actor->chase.base.context, VORN_RUN_ANY_MODE)) {
        actor->chase.base.animationDurationScale = 32;
        if (TestContext_BeginTargetPursuit(actor->chase.base.context, VORN_RUN_EVADING) &&
            SceneActorContact_MotionFlags(&actor->chase, 0x80)) {
            actor->chase.group.common.gate.counter += 300;
            if (actor->chase.group.common.gate.counter > actor->chase.group.common.gate.duration)
                actor->chase.group.common.gate.counter = actor->chase.group.common.gate.duration;
        }
        if (SceneActor_DispatchContextAction(actor->chase.base.context, 1))
            return;
    }
    {
        u32 state = 3, phase = 1;
        actor->chase.base.state = state;
        actor->chase.base.phase = phase;
        actor->chase.base.behavior = 0;
        actor->chase.base.stateTimer = 0;
        actor->chase.base.stateEntered = 1;
    }
    SceneActorChase_SetControl(&actor->chase, SceneActorReaction_RestoreAfterDelay, 14);
    {
        u32 mask = 16;
        actor->chase.base.behaviorFlags |= mask;
    }
    actor->chase.base.animationDurationScale = 32;
    SceneActorDelay_Prepare(&group->response, actor->chase.base.onAlternateEntry, 7, 60);
    dest = group->destination;
    point = &group->homeRoute;
    dest->x = point->point->x;
    dest->z = point->point->z;
    dest->y = CellHeight(dest, Terrain_GetCellIndex(dest));
    group->destination->pad = 0;
    if (!TryRoute(actor, group->route, &actor->chase.base.body.position,
                  &actor->chase.base.tracking.target->position))
        Callback_InvokeActor(actor, group->fallback);
}

// Tentative scene-actor family names; behavior inferred from static accesses.

void SceneActorCollision_InitBody(struct ChaseActor *, void *, void *, void *, void *);

void SceneActorCollision_InitAttack(struct ChaseActor *, void *, void *, void *, u32, void *);

void SceneActorCollision_InitExternalAttack(struct ChaseActor *, struct ContactCollider *, void *,
                                            void *, void *, u32, void *);

void Vorn_OnCollisionResponse(struct ContactCollider *, struct ContactCollider *, struct ChaseActor *);

void Vorn_OnContactEvent(u8 *, struct ContactCollider *, struct ChaseActor *);

void Vorn_OnGrabContact(struct ContactCollider *, struct ContactCollider *, struct Vorn *);

void SceneActor_InitContextColliders(struct ChaseActor *p)
{
    struct ContactPosition size, offset;
    struct Vorn *context = p->base.context;
    size.x = 0x40;
    size.y = 0x80;
    size.z = 0x40;
    offset.x = 0;
    offset.y = 0x80;
    offset.z = 0;
    SceneActorCollision_InitBody(p, &size, &offset, Vorn_OnCollisionResponse, p);
    size.x = 0x40;
    size.y = 0x64;
    size.z = 0x40;
    offset.x = 0;
    offset.y = 0x80;
    offset.z = 0;
    SceneActorCollision_InitAttack(p, &size, &offset, Vorn_OnContactEvent, 0, p);
    size.x = 0x40;
    size.y = 0x64;
    size.z = 0x40;
    offset.x = 0;
    offset.y = 0x80;
    offset.z = 0;
    SceneActorCollision_InitExternalAttack(p, &context->attackCollider, &size, &offset,
                                           Vorn_OnGrabContact, 1, p);
}

// Tentative scene-actor family names; behavior inferred from static accesses.

void SceneActorAnimation_SelectDirectionalEntry(struct RoomActor *, s32);

s32 Anim_Step(void *, void *);

void SceneActor_ResetContextAnimation(struct Vorn *actor)
{
    struct Vorn *context = actor->chase.base.context;
    context->field6D6 = 0;
    context->runFlags = 0;
    context->grabCooldown = 0;
    context->fleeTimer = 0;
    Memory_Clear(actor->chase.group.destination, 8);
    Memory_Clear(&context->vector6E0, 8);
    Memory_Clear(&context->grabTargetPosition, 8);
    SceneActorReaction_ResetResponseState(&actor->chase.group.response, "voncom.c", 0x2F8);
    SceneActorMovement_ResolveRoutePosition(actor);
    SceneActorAnimation_SelectDirectionalEntry((void *)actor, 0);
    {
        struct SceneActorAnimationTileDrawable *drawable = actor->chase.base.drawable;
        Anim_Step(&drawable->tile, &drawable->resource);
    }
}

void Vorn_OnAnimationCleanup(void)
{
}

s32 SceneActorProfiles_FindOrAdd(u32, u32);

void Vorn_InitActorProfile(struct ChaseActor *p)
{
    p->base.profileMode = 0;
    p->base.profileId = SceneActorProfiles_FindOrAdd(0x19, 0);
}

static u16 sVornAnimationEvents[] = {0x150, 0x150, 0x1E0, 0xB4, 0x1E0, 0x1E0};

u16 Vorn_GetAnimationEvent(void *object)
{
    struct RoomActor *actor = object;
    struct SceneActorAnimationTileDrawable *drawable = actor->drawable;
    struct AnimSprite *anim = &drawable->tile;
    u16 event;
    if (anim->elapsed) {
        event = 0;
    } else {
        u32 mask = 0x10000;
        actor->statusFlags |= mask;
        event = sVornAnimationEvents[anim->frameIndex];
    }
    return event;
}

/* Vorn_SelectRandomBehavior: Selects a different random eight-byte behavior entry and resets its cursor; behavior interpretation is tentative */

void Vorn_SelectRandomBehavior(struct ChaseActor *actor)
{
    struct SceneActorRouteCursor *p = (void *)&actor->group.homeRoute;
    struct SceneActorRouteCursor *q = p;
    u8 n;
    n = Mod(FallingObject_Random(), p->definition->pointCount);
    if (n == p->pointIndex)
        n = Mod(n + 1, p->definition->pointCount);
    q->pointIndex = n;
    q->waitTimer = 0;
    q->point = (struct SceneActorRoutePoint *)Path_GetPointData(q->definition) + q->pointIndex;
}

s32 Math_Atan2(s32, s32);

static inline u32 Route_Random(void)
{
    u32 offset;
    gRandomIndex = (gRandomIndex + 1) & 1023;
    offset = gRandomIndex * 2;
    return *(u16 *)(offset + (u32)RANDOM_TABLE_ADDR);
}

static inline void Route_SelectRandom(struct SceneActorRouteCursor *cursor)
{
    struct SceneActorRouteCursor *p = cursor;
    struct SceneActorRouteCursor *q = p;
    u8 n;
    n = Mod(Route_Random(), p->definition->pointCount);
    if (n == p->pointIndex)
        n = Mod(n + 1, p->definition->pointCount);
    q->pointIndex = n;
    q->waitTimer = 0;
    q->point =
        (struct SceneActorRoutePoint *)Path_GetPointData((void *)q->definition) + q->pointIndex;
}

static inline s32 Dot(struct ContactPosition *a, struct ContactPosition *b)
{
    return a->x * b->x + a->z * b->z;
}

/* Chase_CellAt, Chase_Height and Chase_SnapToRoute as this function spells them: the cell index is
   computed into x itself (x = Chase_CellIndex(x, z)), so x, the index and the result share one
   register (fix.py sp_result_into_arg). */

static inline s32 Chase_CellAt_(struct ContactPosition *position)
{
    s32 x = position->x >> 8;
    x = Chase_CellIndex(x, position->z >> 8);
    return x;
}

static inline u32 Chase_Height_(struct ContactPosition *position)
{
    return Chase_HeightAt(Chase_CellAt_(position), position);
}

static inline void Chase_SnapToRoute_(struct ContactPosition *p,
                                      struct SceneActorRouteCursor *route)
{
    p->x = route->point->x;
    p->z = route->point->z;
    p->y = Chase_Height_(p);
}

void Vorn_SelectRouteAwayFromTarget(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    struct SceneActorRouteCursor *route = (void *)&actor->group.homeRoute;
    u8 selected = 0;
    struct ContactPosition dir;
    struct ContactPosition delta;
    u8 angle;
    struct SceneActorRoutePoint *entry;
    s32 i;
    u8 found;
    angle = Math_Atan2(actor->base.tracking.target->position.x - actor->base.body.position.x,
                       actor->base.tracking.target->position.z - actor->base.body.position.z);
    dir.x = (gSineTable[(angle + 64) & 255] * 10) >> 12;
    dir.z = (gSineTable[angle] * 10) >> 12;
    entry = (void *)Path_GetPointData(route->definition);
    found = 0;
    for (i = 0; i < route->definition->pointCount; i++) {
        delta.x = entry->x - actor->base.body.position.x;
        delta.z = entry->z - actor->base.body.position.z;
        if (Dot(&dir, &delta) < 0) {
            u32 point = *((u32 *)entry);
            if (point == *(u32 *)group->homeRoute.point)
                continue;
            selected = i;
            found = 1;
            break;
        }
        entry++;
    }

    if (!found) {
        Route_SelectRandom((void *)&group->homeRoute);
    } else {
        route->pointIndex = selected;
        route->waitTimer = 0;
        route->point = entry;
    }
    Chase_SnapToRoute_(group->destination, (void *)&group->homeRoute);
    if (!Chase_TryRoute(actor, group->route, &actor->base.body.position, group->destination)) {
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0);
        Chase_SetState(actor, 3, 0, 0);
    } else {
        (group->destination)->pad = 1;
    }
}

void Vorn_ReadDelayedScript(struct ChaseActor *actor)
{
    struct Vorn *ctx = actor->base.context;

    if (Script_SeekToKeyword(0x78) != 0) {
        s32 script, delay;

        if (Script_GetPc() != 0)
            script = Script_GetValue();
        else
            script = 0;
        ctx->delayedScript = script;

        if (Script_GetPc() != 0)
            delay = Script_GetValue();
        else
            delay = 0;
        ctx->delayedScriptDelay = delay;
        ctx->delayedScriptTimer = 0;
    } else {
        ctx->delayedScript = 0;
        ctx->delayedScriptDelay = 0;
        ctx->delayedScriptTimer = 0;
    }
}

// confidence=low: context script 624 is invoked once the byte-sized delay expires.

void Vorn_UpdateDelayedScript(struct ChaseActor *actor)
{
    struct Vorn *context = actor->base.context;
    if (context->delayedScript) {
        context->delayedScriptTimer++;
        if (context->delayedScriptTimer >= context->delayedScriptDelay) {
            Script_Call(context->delayedScript, 0);
            context->delayedScript = 0;
            context->delayedScriptDelay = 0;
            context->delayedScriptTimer = 0;
        }
    }
}

// confidence=low: starts the target-pursuit route and resets pursuit timers and callbacks.

void SceneBody_StartRoute(void *, void *, u32, u32, u32);

void Vorn_SelectRouteAwayFromTarget(struct ChaseActor *actor);

struct VornResponseFlags {
    s16 bits : 16;
};

static inline u8 Vorn_HasPursuitFlag(struct VornResponseFlags *const *cursor, u16 mask)
{
    u16 value = (*cursor)->bits;
    value &= mask;
    if (value)
        return 1;
    return 0;
}

static inline u8 Vorn_TestResponseFlags(struct VornResponseFlags *flags, u32 mask)
{
    u16 value = flags->bits;
    if (value & mask)
        return 1;
    return 0;
}

static inline void Vorn_SetResponseFlags(struct VornResponseFlags *flags, u16 bits)
{
    flags->bits |= bits;
}

static inline void SetFlags(u16 bit, u16 *field)
{
    struct Flags {
        s16 bits : 16;
    };
    struct Flags *p = (void *)field;
    p->bits |= bit;
}

static inline void StartRoute(void *body, void *path, struct SceneActorChaseGroup *group)
{
    u32 index = group->homeRoute.activeBranch ^ 1;
    u8 *routes = group->homeRoute.branches;
    SceneBody_StartRoute(body, path, routes[index], 0, 0);
}

u8 Vorn_BeginEvade(struct Vorn *actor, u32 reset)
{
    struct Vorn *context = actor->chase.base.context;
    struct SceneActorChaseGroup *group = &context->chase.group;
    struct VornResponseFlags *flags;
    u32 *field;
    s32 mask;
    u16 bit;
    if (context->evadeCooldown)
        return 0;
    flags = (struct VornResponseFlags *)&context->runFlags;
    if (reset != 1 && Vorn_HasPursuitFlag(&flags, VORN_RUN_EVADING) && !Vorn_TestResponseFlags(flags, VORN_RUN_AT_REST))
        return 0;
    context->evadeCooldown = 60;
    Vorn_SetResponseFlags(flags, VORN_RUN_EVADING);
    flags->bits &= ~VORN_RUN_AT_REST;
    context->evadeCallTimer = 60;
    if (reset == 1)
        StartRoute(&actor->chase.base.body.id, &group->homeRoute, group);
    Vorn_SelectRouteAwayFromTarget(&actor->chase);
    field = &actor->chase.base.behaviorFlags;
    mask = ~16;
    *field &= mask;
    Chase_SetBehavior(&actor->chase, VORN_ACTION_RUN_ROUTE);
    SceneActorChase_SetControl(&actor->chase, actor->chase.base.onStanding, 0);
    MonsterInit_SetMotionControl(&actor->chase, Vorn_UpdateEvadeWatch, 37);
    bit = 4;
    bit |= actor->chase.group.common.gate.flags;
    actor->chase.group.common.gate.flags = bit;
    SetFlags(0x80, &actor->chase.base.motionFlags);
    actor->chase.group.common.gate.counter = actor->chase.group.common.gate.duration;
    {
        struct SceneActorChaseTracking *tracking = &actor->chase.base.tracking;
        u32 bit = 8;
        bit |= tracking->flags;
        tracking->flags = bit;
    }
    actor->chase.base.behaviorFlags |= 0x80;
    return 1;
}

void Vorn_InitMotionLimits(struct Vorn *p)
{
    p->retreatRequests = 0;
    p->minimumDistance = 0x10000;
    p->maximumDistance = 0x90000;
}

/* This class's own copies of the shared chase inlines it compiles differently. */

static inline u8 Vorn_TryRoute(struct ChaseActor *actor, void *route,
                               struct ContactPosition *position, struct ContactPosition *target)
{
    if (Nav_IsPositionInMesh(route, position, target)) {
        s32 result = Terrain_ApplyBlocked(route, position, target);
        if (result) {
            if (result != 2)
                Memory_Clear(SceneActorChase_MotionOf(actor), 8);
            return 1;
        }
    }
    SceneActorChase_ClearBits(SceneActorChase_MotionFlagsOf(actor), 0x200);
    return 0;
}

// Tentative: searches progressively shorter cardinal routes around the actor.

u8 SceneActorTerrain_CanTraverseCell(u32, u32, u32, u32);

static inline s32 Vorn_RoundDirection(s32 n)
{
    if (n >= 0)
        return n >> 6;
    return -((-n) >> 6);
}

static inline s32 Vorn_SweepEscapeCells(struct ChaseActor *actor, s32 range)
{
    struct EngineMap **cachedMapSlot = &gTerrainMap;
    s32 cell = actor->base.terrainCell;
    u32 height = SceneActorChase_HeightAt(cell, &actor->base.body.position);
    u32 shape = SceneActorChase_CellProperties(cell)->attributes >> 4;
    s32 direction = Vorn_RoundDirection(actor->base.body.direction + 32) & 3;
    s32 next;
    s32 i;
    struct EngineMap **completionMapSlot;

    switch (direction) {
        case 0:
            next = cell + 1;
            i = 0;
            if (i < range)
                do {
                    if (!SceneActorTerrain_CanTraverseCell(cell, next, height, shape))
                        break;
                    next++;
                } while (++i < range);
            goto east;
        case 1:
            next = cell + SceneActorChase_MapWidth(*cachedMapSlot);
            i = 0;
            completionMapSlot = (struct EngineMap **)0x030052F4;
            if (i < range)
                do {
                    if (!SceneActorTerrain_CanTraverseCell(cell, next, height, shape))
                        goto south;
                    next += SceneActorChase_MapWidth(*cachedMapSlot);
                } while (++i < range);
            return next - Ghoul_MapWidth(completionMapSlot);
        case 2:
            next = cell - 1;
            i = 0;
            if (i < range)
                do {
                    if (!SceneActorTerrain_CanTraverseCell(cell, next, height, shape))
                        break;
                    next--;
                } while (++i < range);
            goto west;
        case 3:
            next = cell - SceneActorChase_MapWidth(*cachedMapSlot);
            i = 0;
            completionMapSlot = (struct EngineMap **)0x030052F4;
            if (i < range)
                do {
                    if (!SceneActorTerrain_CanTraverseCell(cell, next, height, shape))
                        goto north;
                    next -= SceneActorChase_MapWidth(*cachedMapSlot);
                } while (++i < range);
            return next + Ghoul_MapWidth(completionMapSlot);
        default:
            goto home;
    }
east:
    return next - 1;
south:
    return next - Ghoul_MapWidth(cachedMapSlot);
west:
    return next + 1;
north:
    return next + Ghoul_MapWidth(cachedMapSlot);
home:
    return actor->base.terrainCell;
}

u8 Vorn_SelectReachableEscapeCell(struct ChaseActor *actor, u32 savedDirection)
{
    struct ContactPosition target;
    struct SceneActorChaseGroup *group;
    s32 tries;
    u32 found = 0;
    s32 range = 2;
    s32 dest;
    while (!found && range > 0) {
        for (tries = 0; tries < 4; tries++) {
            dest = Vorn_SweepEscapeCells(actor, range);
            if (dest != actor->base.terrainCell) {
                found = 1;
                break;
            }
            actor->base.body.direction += 64;
        }
        range--;
        actor->base.body.direction = savedDirection;
    }

    SceneActorChase_CellCenter(dest, &target);

    group = &actor->group;
    if (!Vorn_TryRoute(actor, group->route, &actor->base.body.position, &target)) {
        Callback_InvokeActor(actor, group->fallback);
        return 0;
    }
    return 1;
}

u8 Vorn_SelectReachableEscapeCell(struct ChaseActor *, u32);

struct VornRetreatFlags {
    s16 bits : 16;
};

static inline void Vorn_AdjustContextFlags(struct Vorn *body, u16 set, u32 clear)
{
    u16 bit = set;
    struct VornRetreatFlags *flags = (void *)&body->runFlags;
    flags->bits |= bit;
    flags->bits &= ~clear;
}

static inline u32 Vorn_RandomSample(void)
{
    gRandomIndex = (gRandomIndex + 1) & 1023;
    return ((const u16 *)RANDOM_TABLE_ADDR)[gRandomIndex];
}

static inline u32 Vorn_ScatterDirection(const u8 *heading, u32 sample)
{
    return (sample & 63) + *heading;
}

static inline u8 Vorn_TryTrackedCell(void *object)
{
    struct ChaseActor *actor = object;
    struct SceneActorChaseGroup *group = SceneActorChase_GroupOf(object);
    struct SceneActorChaseTracking *tracking = &actor->base.tracking;
    u32 cell;
    struct ContactPosition target;
    SceneActorChase_SnapToRoute(group->destination, &group->homeRoute);
    cell = SceneActorChase_CellAt(&tracking->target->position);
    if (cell == actor->base.terrainCell ||
        SceneActorChase_Bits32(&gPlayers[0]->statusFlags, 0x20000)) {
        SceneActor_DispatchContextAction(actor->base.context, 0);
        return 0;
    }
    SceneActorChase_CellCenter(cell, &target);
    if (!SceneActorChase_TryRoute(object, group->route, &actor->base.body.position, &target)) {
        Callback_InvokeActor(actor, group->fallback);
        return 0;
    }
    return 1;
}

u32 Vorn_SelectRetreatRoute(struct ChaseActor *actor, u32 reset)
{
    struct Vorn *body = actor->base.context;
    struct SceneActorChaseGroup *group = &actor->group;
    u8 old;
    if ((!reset) && body->retreatCooldown)
        return 0;
    body->retreatCooldown = 60;
    SceneActorChase_ClearActorFlags(actor, 0x10);
    Vorn_AdjustContextFlags(body, VORN_RUN_RETREATING, VORN_RUN_RETREAT_ARRIVED);
    SceneActorReaction_ResetResponseState(&group->response, "voncom.c", 0x486);
    body->retreatRequests++;
    if (actor->base.tracking.distance < body->minimumDistance) {
        old = actor->base.body.direction;
        actor->base.body.direction = actor->base.tracking.heading + 0x80;
        if (!Vorn_SelectReachableEscapeCell(actor, old))
            return 0;
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0x10);
        SceneActorChase_SetBehavior(actor, VORN_ACTION_RETREAT_RUN);
        // concession-ok(duplicate-branches): the ROM keeps the far-target and in-range arms as two full copies, so the original wrote a separate arm per distance band whose code coincides
    } else if (actor->base.tracking.distance > body->maximumDistance) {
        old = actor->base.body.direction;
        actor->base.body.direction =
            Vorn_ScatterDirection(&actor->base.tracking.heading, Vorn_RandomSample());
        if (!actor->base.tracking.target)
            actor->base.tracking.target = &((struct SceneActorChasePlayer *)gPlayers[0])->target;
        if ((!Vorn_TryTrackedCell(actor)) && (!Vorn_SelectReachableEscapeCell(actor, old)))
            return 0;
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0x10);
        SceneActorChase_SetBehavior(actor, VORN_ACTION_RETREAT_RUN);
    } else {
        old = actor->base.body.direction;
        actor->base.body.direction =
            Vorn_ScatterDirection(&actor->base.tracking.heading, Vorn_RandomSample());
        if (!actor->base.tracking.target)
            actor->base.tracking.target = &((struct SceneActorChasePlayer *)gPlayers[0])->target;
        if ((!Vorn_TryTrackedCell(actor)) && (!Vorn_SelectReachableEscapeCell(actor, old)))
            return 0;
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0x10);
        SceneActorChase_SetBehavior(actor, VORN_ACTION_RETREAT_RUN);
    }
    {
        u32 bit = 4;
        actor->base.statusFlags |= bit;
    }
    return 1;
}

#define gRandomTableIndex gRandomIndex

s32 SceneActorRegistry_CountLiving(void);

s32 SceneActorRegistry_CountLivingByCategory(s32);

void Vorn_UpdateLastActorScript(void);

inline static s32 RandomByte_TrySoloAction(void)
{
    gRandomIndex = (gRandomIndex + 1) & 0x3FF;
    return (u8)((const u16 *)0x0203B400)[gRandomIndex];
}

void Vorn_TryLastActorScript(struct Vorn *actor)
{
    struct Vorn *vorn = actor;
    s32 evading;
    u32 mask;
    if (SceneActor_ActionsBlocked((struct ChaseActor *)actor))
        return;
    mask = 0xE33F;
    if (actor->chase.base.motionFlags & mask)
        return;
    if (!vorn->lastActorScript)
        return;
    evading = VORN_RUN_EVADING;
    if (!SceneActorChase_TestField(&vorn->runFlags, evading))
        return;
    if (SceneActorRegistry_CountLivingByCategory(0x19) > 1)
        return;
    if (SceneActorRegistry_CountLiving() > 1)
        return;
    if (vorn->lastActorTimer)
        vorn->lastActorTimer--;
    else {
        vorn->lastActorTimer = 0xF0;
        if (RandomByte_TrySoloAction() <= 0x9F)
            return;
        if (!vorn->lastActorScript)
            return;
        Chase_SetState(&actor->chase, 3, 0, 0);
        SceneActorChase_SetControl(&actor->chase, Vorn_UpdateLastActorScript, 0x2A);
    }
}

void Vorn_ReadHiddenStartOptions(struct Vorn *ctx)
{
    if (Script_SeekToKeyword(0x73)) {
        s32 hidden;

        if (Script_GetPc())
            hidden = Script_GetValue();
        else
            hidden = 0;
        ctx->startHidden = hidden;

        if ((u8)hidden == 1) {
            ctx->lastActorScript = 0;
        } else {
            ctx->lastActorScript = Script_GetPc() ? Script_GetValue() : 0;
        }
    }
}

void Vorn_RunLastActorScript(struct Vorn *context)
{
    if (context->lastActorScript) {
        Script_Call(context->lastActorScript, 0);
        context->lastActorScript = 0;
    }
}

void Vorn_ReadFleeDuration(struct Vorn *ctx)
{
    if (Script_SeekToKeyword(0x50) != 0) {
        ctx->fleeDuration = (Script_GetPc() != 0) ? Script_GetValue() : 300;
    } else {
        ctx->fleeDuration = 300;
    }
    ctx->fleeTimer = ctx->fleeDuration;
}

static inline u32 Vorn_ActorFlags(struct Vorn *actor, u32 mask)
{
    return actor->chase.base.behaviorFlags & mask;
}

static inline u8 Vorn_TestContext(struct Vorn *context, u16 mask, struct VornResponseFlags **field)
{
    struct VornResponseFlags *flags = (void *)&context->runFlags;
    u16 value = flags->bits;
    value &= mask;
    *field = flags;
    if (value)
        return 1;
    return 0;
}

static inline void Vorn_SetTimedMotion(struct Vorn *actor, void *callback, u32 duration)
{
    actor->chase.base.pendingControl = (u32)callback;
    actor->chase.base.pendingControlData = 0;
    actor->chase.base.pendingControlRelease = 0;
    actor->chase.base.pendingControlKind = duration;
    actor->chase.base.pendingControlFlags = 1;
}

static inline void Vorn_SetTrackingFlags(struct SceneActorChaseTracking *tracking, u8 bits)
{
    tracking->flags = bits | tracking->flags;
}

static inline void Vorn_ResetContext(struct Vorn *vorn)
{
    struct SceneActorChaseTracking *motion;
    struct SceneActorRegistryControl *control;
    u16 *flags;
    vorn->chase.base.animationDurationScale = 64;
    vorn->chase.group.common.gate.flags = 0;
    vorn->chase.group.common.gate.counter = 0;
    flags = &vorn->chase.base.motionFlags;
    {
        s32 mask = ~0x380;
        *flags = mask & (*flags);
    }
    motion = &vorn->chase.base.tracking;
    {
        s32 mask = ~0x18;
        motion->flags = mask & motion->flags;
    }
    control = &vorn->chase.group.common.control;
    if (Vorn_ActorFlags(vorn, 0x200000)) {
        u32 *state = &vorn->chase.base.statusFlags;
        s32 mask = ~ROOM_ACTOR_STATUS_INTERACTING;
        *state = mask & (*state);
        {
            s32 mask = ~0x200;
            *flags = mask & (*flags);
        }
        control->mode = 0;
        control->targetId = 0;
        control->timer = 0;
    }
    {
        s32 mask = ~0x400;
        *flags = mask & (*flags);
    }
    vorn->chase.group.turn.turnsRemaining = 255;
}

void Vorn_BeginFleeWithItem(struct Vorn *actor, u32 reset, const void *unused, u32 unused2)
{
    struct Vorn *ctx = actor->chase.base.context;
    struct SceneActorChaseGroup *group = &ctx->chase.group;
    struct VornResponseFlags *flags;
    u32 mask;

    if (ctx->fleeCooldown)
        return;
    if (Vorn_TestContext(ctx, VORN_RUN_WITH_ITEM, &flags) && !Vorn_TestResponseFlags(flags, VORN_RUN_AT_REST))
        return;
    ctx->fleeCooldown = 60;
    Vorn_ResetContext(ctx);
    Vorn_SetResponseFlags(flags, VORN_RUN_WITH_ITEM);
    flags->bits &= ~VORN_RUN_AT_REST;
    ctx->fleeTimer = ctx->fleeDuration;
    actor->chase.base.body.direction = actor->chase.base.reactionDirection;
    if (reset == 1)
        SceneBody_StartRoute(&actor->chase.base.body.id, &group->homeRoute,
                             group->homeRoute.branches[1 ^ group->homeRoute.activeBranch], 0, 0);
    Vorn_SelectRouteAwayFromTarget(&actor->chase);
    mask = 4;
    actor->chase.base.statusFlags = mask | actor->chase.base.statusFlags;
    {
        s8 mask = ~16;
        actor->chase.base.behaviorFlags = mask & actor->chase.base.behaviorFlags;
    }
    SceneActorChase_SetBehavior(actor, VORN_ACTION_RUN_ROUTE);
    SceneActorChase_SetControl(actor, actor->chase.base.onStanding, 0);
    Vorn_SetTimedMotion(actor, Vorn_UpdateFleeRest, 35);
    Vorn_SetTrackingFlags(&actor->chase.base.tracking, 8);
    {
        u32 mask = 128;
        actor->chase.base.behaviorFlags = mask | actor->chase.base.behaviorFlags;
    }
}

static inline u32 TestMotionFlag(struct Vorn *p, u32 mask)
{
    return (p->chase.base.motionFlags & mask);
}

u8 SceneActor_IsFacingNearbyTarget(struct Vorn *p)
{
    struct Vorn *context = p->chase.base.context;
    if (context->grabCooldown)
        return 0;
    if (TestMotionFlag(p, 0x100))
        return 0;
    if (p->chase.base.tracking.distance > 0xFFFF)
        return 0;
    if (RotationPhase_HeadingDistance(p->chase.base.tracking.heading,
                                      p->chase.base.body.direction) > 0x12)
        return 0;
    return 1;
}

void Vorn_TickGrabCooldown(struct ChaseActor *p)
{
    struct Vorn *context = p->base.context;
    if (context->grabCooldown)
        context->grabCooldown--;
}

void Vorn_ResetRecoveryMode(struct Vorn *vorn)
{
    vorn->otherVornEvading = 0;
}

void SceneStimulus_AddTagged(s16 a, s16 b, s16 c, s16 d, u8 e, u16 f);

void Vorn_TickSound(struct ChaseActor *actor)
{
    struct Vorn *ctx = actor->base.context;

    if (ctx->evadeCallTimer == 0) {
        struct ContactPosition *vec;

        ctx->evadeCallTimer = 60;
        Sound_PlaySong(0x1CF);
        vec = Player_GetEffectivePosition(0);
        if (vec != 0) {
            SceneStimulus_AddTagged(vec->x, vec->z, 0, 0, 0x80, (u16)actor->base.body.id);
        }
    } else {
        ctx->evadeCallTimer--;
    }
}

static inline u32 Vorn_CellHeight(struct ContactPosition *position, u32 cell)
{
    u32 shape, height;
    u8 *data = TerrainModifiers_FindCellOverride(cell, 1);
    if (data)
        data += 4;
    else {
        struct EngineMap *map = gTerrainMap;
        u32 offset = cell * 4 + 12;
        data = map->cells + offset;
    }
    shape = *data >> 4;
    height = (*data & 15) << 8;
    if (shape == 1)
        goto slopeZ;
    if (shape == 2)
        goto slopeX;
    goto done;
slopeZ:
    height -= (u8)position->z;
    goto done;
slopeX:
    height -= (u8)position->x;
done:
    return height;
}

/* Restores the saved route after a context response; interpretation is tentative. */

void Vorn_TickSound(struct ChaseActor *actor);

void Vorn_SendMessage(struct ChaseActor *actor);

void SceneActorAttachment_ReplaceResponseSlot(void *, u32, u32, u32);

static inline u32 Vorn_Mask16(struct Vorn *p, u32 mask)
{
    return p->chase.base.motionFlags & mask;
}

static inline u8 Vorn_TestBody(struct Vorn *p, u32 mask)
{
    if (p->runFlags & mask)
        return 1;
    return 0;
}

static inline u32 Vorn_MaskLow(struct Vorn *p, u32 mask)
{
    return p->chase.base.behaviorFlags & mask;
}

static inline void Vorn_SnapTarget(struct ContactPosition *out,
                                   struct SceneActorChaseRoutePoint *point)
{
    out->x = point->x;
    out->z = point->z;
    out->y = Vorn_CellHeight(out, Terrain_GetCellIndex(out));
}

static inline void Vorn_Resume(struct Vorn *input, struct SceneActorChaseGroup *group, u32 *flags)
{
    struct Vorn *actor = input;
    struct ContactPosition target;
    struct SceneActorRegistryRoute *point;
    actor->chase.base.animationDurationScale = 64;
    actor->chase.group.common.gate.flags = 0;
    actor->chase.group.common.gate.counter = 0;
    Chase_ClearBits(&actor->chase.base.motionFlags, 0x380);
    {
        struct SceneActorChaseTracking *motion = &actor->chase.base.tracking;
        u32 mask = ~0x18;
        motion->flags = mask & motion->flags;
    }
    {
        struct SceneActorRegistryControl *control = &actor->chase.group.common.control;
        if (Vorn_MaskLow(actor, 0x200000)) {
            SceneActorChase_ClearWordFlags(flags, ROOM_ACTOR_STATUS_INTERACTING);
            Chase_ClearBits(&actor->chase.base.motionFlags, 0x200);
            {
                control->mode = 0;
                control->targetId = 0;
                control->timer = 0;
            }
        }
    }
    Chase_ClearBits(&actor->chase.base.motionFlags, 0x400);
    actor->chase.group.turn.turnsRemaining = 255;
    SceneActorAttachment_ReplaceResponseSlot(actor, 0, 2, 0x19);
    SceneActorAnimation_SelectDirectionalEntry(&actor->chase.base, 0);
    SceneActorChase_SetControl(&actor->chase, SceneActorReaction_RestoreAfterDelay, 14);
    SceneActorChase_SetState(&actor->chase, 3, 1, 0);
    SceneActorDelay_Prepare(&group->response, actor->chase.base.onAlternateEntry, 7, 60);
    {
        u32 mask = 16;
        u32 *field = &actor->chase.base.behaviorFlags;
        u32 value = *field;
        value |= mask;
        *field = value;
    }
    Chase_ClearBits(&actor->chase.base.reactionFlags, 0x9c9);
    SceneBody_StartRoute(&actor->chase.base.body.id, &group->homeRoute, group->homeRoute.routeId,
                         group->homeRoute.parameterB, group->homeRoute.pointId);
    point = &group->homeRoute;
    Vorn_SnapTarget(&target, point->point);
    group->destination->pad = 1;
    if (!SceneActorChase_TryRoute(&actor->chase, group->route, &input->chase.base.body.position,
                                  &target))
        Callback_InvokeActor(input, group->fallback);
}

void Vorn_ResumeRouteAfterReaction(void *object)
{
    struct Vorn *actor = object;
    struct SceneActorChaseGroup *group = &actor->chase.group;
    struct Vorn *body;
    u32 *flags;
    u32 gateCounter;
    if (SceneActor_ActionsBlocked((struct ChaseActor *)actor))
        return;
    if (Vorn_Mask16(actor, 0xe33f))
        return;
    if (!Vorn_Mask16(actor, 0x80))
        return;
    {
        u32 mask = 4;
        actor->chase.base.statusFlags |= mask;
    }
    body = actor->chase.base.context;
    gateCounter = group->common.gate.counter;
    flags = &actor->chase.base.statusFlags;
    if (gateCounter) {
        if ((actor->chase.base.controlKind == 0x25) && Vorn_TestBody(body, VORN_RUN_EVADING))
            Vorn_TickSound(object);
        return;
    }
    if (Vorn_TestBody(body, VORN_RUN_EVADING)) {
        Vorn_Resume(actor, group, flags);
        Chase_ClearBits(&((struct Vorn *)actor->chase.base.context)->runFlags, VORN_RUN_AT_REST | VORN_RUN_EVADING);
        SceneActorChase_ClearWordFlags(flags, 4);
        Vorn_SendMessage(&actor->chase);
    } else if (Vorn_TestBody(body, VORN_RUN_RETREATING)) {
        Vorn_Resume(actor, group, flags);
        Chase_ClearBits(&((struct Vorn *)actor->chase.base.context)->runFlags, VORN_RUN_RETREATING | VORN_RUN_RETREAT_STARTED | VORN_RUN_RETREAT_ARRIVED);
        SceneActorChase_ClearWordFlags(flags, 4);
        Vorn_SendMessage(&actor->chase);
    }
}

// confidence=low: dispatches response, pursuit, and retreat actions from context flags.

static inline u8 TestActor(struct Vorn *p, u32 mask)
{
    if (p->runFlags & mask)
        return 1;
    return 0;
}

static inline u8 TestValue(u32 value)
{
    if (value)
        return 1;
    return 0;
}

u8 SceneActor_DispatchContextAction(struct Vorn *vorn, u32 reset)
{
    struct Vorn *actor = vorn;
    u16 *flags;
    u32 first;
    u32 mask;
    if (TestActor(actor, VORN_RUN_WITH_ITEM)) {
        if (reset == 1) {
            vorn->fleeCooldown = 0;
            SetFlags(VORN_RUN_AT_REST, &vorn->runFlags);
        }
        Vorn_BeginFleeWithItem(actor, reset, "voncom.c", 0x60B);
        return 1;
    }
    mask = VORN_RUN_EVADING;
    first = vorn->runFlags & mask;
    flags = &vorn->runFlags;
    first = TestValue(first);
    if (first) {
        if (reset == 1)
            vorn->evadeCooldown = 0;
        Vorn_BeginEvade(actor, reset);
        return 1;
    }
    if (SceneActorChase_TestField(flags, VORN_RUN_RETREATING)) {
        if (reset == 1)
            vorn->retreatCooldown = 0;
        if (SceneActor_IsFacingNearbyTarget(actor)) {
            Vorn_SelectRecoveryAction(actor, "voncom.c", 0x61F);
            return 1;
        }
        Vorn_SelectRetreatRoute(&actor->chase, reset);
        return 1;
    }
    return 0;
}

// confidence=low: enters directional animation three when the contact-ready flag is set.

u8 Vorn_BeginContactAnimation(struct ChaseActor *actor)
{
    SceneActorChase_BeginContactAnimation(actor);
    return SceneActor_DispatchContextAction((struct Vorn *)actor, 0);
}

void SceneActorTarget_ResetContactResponse(void *);

u8 Vorn_UpdateContactResponse(struct ChaseActor *actor)
{
    struct SceneActorContactTracking *motion;
    void *work;
    void **nodeSlot;
    struct SceneActorContactNode *contact;
    struct SceneActorContactTarget *target;
    u16 cell;
    u32 *actionFlags;
    if (SceneActorContact_MotionFlags(actor, 0x10))
        return 0;
    if ((u8)Callback_InvokeActor(actor, actor->base.targetQuery))
        return 1;
    if (!SceneActorContact_TestTrackingOwned((void *)&actor->base.tracking, 1, &motion))
        return 0;
    {
        u16 flags;
        SCENE_ACTOR_CONTACT_READ_MOTION_FIELD(flags, SceneActorContact_MotionField(actor));
        if (flags & 0x100)
            return 0;
    }
    nodeSlot = &actor->group.contactNode;
    if (!actor->base.tracking.limit)
        return 0;
    SCENE_ACTOR_CONTACT_FIND_CONTACT(contact, actor);
    if (!contact)
        return 0;
    if (SceneActorContact_QueryMotionField(actor, 0x1000, &work)) {
        SceneActorContacts_ReleaseNode(*nodeSlot);
        SceneActorChase_ClearBits(work, 0x1000);
        *nodeSlot = NULL;
    }
    target = contact->object;
    motion->tracking.target = &target->target;
    cell = target->cell->index;
    work = actor;
    SceneActorChase_ClearFlagComponent(SceneActorContact_GateFromWork(&work), 2);
    if (motion->active) {
        if (SceneActorContact_TestTracking(motion, 8)) {
            if (SceneActorContact_SavedTargetCell(actor) != cell)
                SceneActorContact_SaveTargetCell(actor, cell);
        } else
            SceneActorTarget_ResetContactResponse(actor);
        SceneActorChase_SetReactionFlags(actor, 0x80);
        SceneActorContact_SetTrackingFlags(motion, 0x10);
        return 0;
    }
    if (SceneActorContact_ReadActorFlags(actor, 0x80, &actionFlags))
        return 0;
    *actionFlags |= 0x80;
    SceneActorChase_ClearBits(SceneActorContact_MotionField(actor), 0x100);
    SceneActorReaction_ResetResponseState(&actor->group.response, "voncom.c", 0x689);
    SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0x10);
    SceneActorChase_SetState(actor, 3, 1, 0);
    SceneActorChase_ClearBits(SceneActorContact_MotionField(actor), 0x400);
    actor->group.turn.turnsRemaining = -1;
    SceneActorAnimation_SelectDirectionalEntry(work, 0);
    actor->group.common.control.timer = 0xB4;
    SceneActorAttachment_ReplaceResponseSlot(actor, 0, 1, actor->base.category);
    SceneActorChase_SetReactionFlags(actor, 0x100);
    return 1;
}

u8 Vorn_BeginContactAnimation(struct ChaseActor *);

static inline u8 Test_SelectHitRecovery(struct Vorn *context, u32 mask)
{
    if (context->runFlags & mask)
        return 1;
    return 0;
}

// confidence=low: pending hit flags select recovery control or pursuit/retreat behavior.

u8 Vorn_SelectHitRecovery(struct ChaseActor *actor)
{
    struct Vorn *context = actor->base.context;
    u32 blocked;
    u16 *flags = &context->runFlags;
    s32 mask = ~VORN_RUN_UPHILL;
    u32 foreign;
    *flags = *flags & mask;
    if (!(actor->base.hitAttributes & 0x20000)) {
        if (actor->base.reactionSoundVariant == 0)
            Sound_PlaySong(0x211);
        else
            Sound_PlaySong(0x1CB);
    }
    {
        u32 mask = 0x8002;
        blocked = mask & actor->base.motionFlags;
    }
    if (blocked) {
        u32 mask = ~0x20;
        mask &= actor->base.motionFlags;
        actor->base.motionFlags = mask;
        return 0;
    }
    if (actor->base.hitReactionFlags & 0xC0000) {
        SceneActorChase_SetControl(actor, actor->base.onReaction, 0x12);
        Chase_SetState(actor, 3, 0, 0);
        SceneActorChase_ClearWordFlags(&actor->base.statusFlags, ROOM_ACTOR_STATUS_INTERACTING);
        return 1;
    }
    {
        u32 mask = ~0x20;
        actor->base.motionFlags &= mask;
    }
    if (actor->base.motionFlags & 0x100)
        return 0;
    if (actor->base.hitLockTimer)
        return 0;
    if (Test_SelectHitRecovery(context, VORN_RUN_ANY_MODE))
        return Vorn_BeginContactAnimation((void *)context);
    if (actor->group.hitReactionLatch == 0 && (actor->base.hitResultFlags & 8)) {
        actor->base.hitLockTimer = 45;
        actor->group.hitReactionLatch = 65;
        SceneActorAnimation_SelectDirectionalEntry(actor, 3);
    }
    if (!actor->base.tracking.target)
        return 0;
    foreign = context->otherVornEvading;
    if (foreign == 0) {
        context->evadeCooldown = foreign;
        Vorn_BeginEvade(actor, 1);
    } else {
        Vorn_SelectRetreatRoute(actor, 1);
    }
    return 1;
}

void Vorn_ResumeRouteAfterReaction(void *);

void Vorn_TryRestAnimation(struct ChaseActor *p);

void Vorn_TryUphillRoute(struct ChaseActor *actor);

void Vorn_TryBeginEating(struct ChaseActor *p);

void Vorn_TryLastActorScript(struct Vorn *p);

s32 Vorn_UpdateBehavior(void *p)
{
    Vorn_ResumeRouteAfterReaction(p);
    Vorn_TryRestAnimation(p);
    Vorn_TryUphillRoute(p);
    Vorn_TryBeginEating(p);
    Vorn_TryLastActorScript(p);
    return 1;
}

void Vorn_TickGrabCooldown(struct ChaseActor *p);

u32 Vorn_UpdateActionTimers(struct Vorn *vorn)
{
    struct ChaseActor *actor = &vorn->chase;
    Vorn_TickGrabCooldown(actor);
    switch (actor->base.controlKind) {
        case 12:
        case 13:
        case 34:
        case 35:
        case 37:
        case 41:
        case 42: {
            u32 mask = 4;
            actor->base.statusFlags |= mask;
        } break;
    }
    if (vorn->fleeCooldown)
        vorn->fleeCooldown--;
    if (vorn->evadeCooldown)
        vorn->evadeCooldown--;
    if (vorn->retreatCooldown)
        vorn->retreatCooldown--;
    return 1;
}

void SceneActorRegistry_SendToCategory(s32, s16 *);

void Vorn_SendMessage(struct ChaseActor *actor)
{
    struct Vorn *ctx = actor->base.context;

    if (ctx->evadeAnnounced != 0) {
        s16 message[2];

        message[0] = 7;
        message[1] = actor->base.body.id;
        SceneActorRegistry_SendToCategory(0x19, message);
        ctx->evadeAnnounced = 0;
    }
}

void Vorn_BroadcastPosition(struct ChaseActor *actor)
{
    struct Vorn *context = actor->base.context;
    s16 message[2];
    message[0] = 6;
    message[1] = actor->base.body.id;
    SceneActorRegistry_SendToCategory(0x19, message);
    context->evadeAnnounced = 1;
}

// confidence=low: category messages six/seven toggle the foreign-position notification latch.

void Vorn_OnOtherVornEvading(struct RoomActor *actor, const u16 *message)
{
    if (!SceneActorPlacement_IsUnavailable(actor)) {
        if (message[1] != actor->body.id) {
            struct Vorn *vorn = actor->context;
            vorn->otherVornEvading = 1;
        }
    }
}

// confidence=low: category messages six/seven toggle the foreign-position notification latch.

void Vorn_OnOtherVornEvadeEnd(struct RoomActor *actor, const u16 *message)
{
    if (!SceneActorPlacement_IsUnavailable(actor)) {
        if (message[1] != actor->body.id) {
            struct Vorn *vorn = actor->context;
            vorn->otherVornEvading = 0;
        }
    }
}

u32 Trigger_ConsumePending(void *receiver, u32 count);

s32 Vorn_StealSolarFruit(struct Vorn *p);

// confidence=low: launches the context item, consumes the trigger and restores saved control.

void Vorn_ScriptedTakeSolarFruit(struct ChaseActor *actor)
{
    struct Vorn *context = actor->base.context;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        Vorn_StealSolarFruit(context);
        context->stolenSlot = 0xFFFF;
        Trigger_ConsumePending(actor->base.receiver, 1);
        SceneActorChase_SetControl(actor, actor->base.onStanding, 0);
        Chase_SetState(actor, 2, 0, 2);
    } else {
        ++actor->base.stateTimer;
    }
}

void SceneActorControl_WaitInState(struct ChaseActor *);
void SceneActorControl_BeginIdleControl(struct ChaseActor *);
void SceneActorControl_UpdateSavedControlPhase(struct ChaseActor *);
void SceneActorControl_UpdateTriggerApproach(struct ChaseActor *);
void SceneActorControl_UpdateTriggerPhase(struct ChaseActor *);
void SceneActorControl_UpdateCallbackTrigger(struct ChaseActor *);
static void (*sVornReactionHandlers[])(struct ChaseActor *) = {
    SceneActorControl_WaitInState,
    SceneActorControl_BeginIdleControl,
    SceneActorControl_UpdateSavedControlPhase,
    SceneActorControl_UpdateTriggerApproach,
    SceneActorControl_UpdateTriggerPhase,
    SceneActorControl_UpdateCallbackTrigger,
    NULL,
    NULL,
    NULL,
    Vorn_ScriptedTakeSolarFruit,
};

void Vorn_InitActionTable(struct ChaseActor *actor)
{
    actor->base.scriptedCallbacks = (void **)sVornReactionHandlers;
}

s32 Vorn_UpdateBehavior(void *);

u32 Vorn_UpdateActionTimers(struct Vorn *);

void SceneActorControl_DispatchControl(void *);

s32 Vorn_OnUpdate(struct ChaseActor *actor)
{
    u32 mask;
    Vorn_UpdateBehavior(actor);
    mask = 0x2000;
    if ((actor->base.motionFlags & mask) || actor->base.hitLockTimer == 0) {
        Callback_InvokeActor(actor, actor->base.stateCallbacks[actor->base.state]);
        {
            struct SceneActorChaseTracking *tracking = &actor->base.tracking;
            u32 mask = ~0x20;
            tracking->flags &= mask;
        }
        SceneActorControl_DispatchControl(actor);
    }
    Vorn_UpdateActionTimers((struct Vorn *)actor);
    return 1;
}

void SceneActor_UpdateBehaviorCallbacks(void *);

u32 Vorn_OnRender(void *actor)
{
    SceneActor_UpdateBehaviorCallbacks(actor);
    return 0;
}

void SceneActorEffects_ReleaseResources(void *);

u32 Vorn_OnDestroy(u8 *actor)
{
    SceneActorEffects_ReleaseResources(actor);
    return 0;
}

void *Heap_Alloc(s32 size);

void Memory_Clear(void *dst, s32 bytes);

void SceneActorRegistry_SetObjectContext(void *, void *, s32, s32);

u32 SceneActorReaction_OnEnemyDefault(void);

void SceneActorReaction_ResolvePlacementDamage(void);

void SceneActorScript_OnCommand(void *actor, const u16 *command);

u32 Route_GetCurrentPointFacing(void *);

void AnimData_SelectPaletteBank(void *, s32);

void SceneActorPlacement_HideActor(void *, s32);

void SceneActorBehavior_InstallCallbackTables(void *);

void SceneActorTerrain_ReadScriptParameters(void *);

u8 SceneActorRegistry_LinkActor(void *);

void SceneActorBehavior_InitializeShadow(void *);

u8 Vorn_UpdateContactResponse(struct ChaseActor *actor);

void SceneActorPlacement_ResetStateThree(void);

void SceneActorControl_RestoreInactiveDefaults(struct ChaseActor *);
void SceneActorPlacement_ShowActor(struct RoomActor *);
void SceneActorPlacement_ResumeResetControl(struct RoomActor *);
void SceneActorScript_ApplyRouteStartCommand(struct ChaseActor *, const u16 *);
void SceneActorScript_ApplyTargetResetCommand(struct ChaseActor *, const u8 *);
static void (*sVornScriptCommands[])() = {
    SceneActorControl_RestoreInactiveDefaults,
    SceneActorPlacement_HideActor,
    SceneActorPlacement_ShowActor,
    SceneActorPlacement_ResumeResetControl,
    SceneActorScript_ApplyRouteStartCommand,
    SceneActorScript_ApplyTargetResetCommand,
    Vorn_OnOtherVornEvading,
    Vorn_OnOtherVornEvadeEnd,
};

static inline void VornInit_BeginBehavior(struct ChaseActor *actor, u32 behavior)
{
    MonsterInit_SetState(actor, 0, 0, behavior);
}

static inline void VornInit_ResetFlags(void *object)
{
    struct Vorn *actor = object;
    actor->runFlags = 0;
}

static inline void VornInit_InitializeBody(void *object, u32 *fill)
{
    struct ChaseActor *arg0 = object;
    struct SceneActorChaseGroup *group = &arg0->group;
    struct SceneActorBody *body = &arg0->base.body;
    struct ContactPosition origin;
    s32 mode, secondLimit, firstLimit, gateDuration, identity;
    struct SceneActorRegistryRoute *rt;
    arg0->base.behaviorFlags = 0;
    arg0->base.statusFlags = 0;
    arg0->base.enabled = 0;
    arg0->base.bounceTenths = 8;
    arg0->base.placementFlags = MonsterInit_ReadKeywordHalfword('M', 0);
    arg0->base.animationDurationScale = 0x40;
    MonsterInit_ClearPosition(fill, &origin);
    mode = Script_GetKeywordValue(0x4E, 0);

    MonsterInit_ReadAttacks(arg0);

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
    MonsterInit_ReadTargeting(&arg0->base.tracking);
    if (Script_GetKeywordValue(0x62, 0))
        MonsterInit_SetStatusFlags(arg0, 0x200);
    arg0->base.findScript = MonsterInit_ReadKeywordHalfword(0x46, 0);
    arg0->base.scriptId = MonsterInit_ReadKeywordHalfword(0x52, 0);

    if (Script_SeekToKeyword(0x41)) {
        MonsterInit_SetInitialHealth(arg0, MonsterInit_ReadHalfword(0));
        group->halfHealth = MonsterInit_Half(MonsterInit_GetInitialHealth(arg0));
        arg0->base.bodyPower = MonsterInit_ReadByte(0);
        arg0->base.defense = MonsterInit_ReadByte(0);
        arg0->base.contactReward = MonsterInit_ReadByte(0);
        arg0->base.bodyAttributes = MonsterInit_ReadHalfword(0);
        arg0->base.bodyWeakness = MonsterInit_ReadHalfword(0);
    }

    MonsterInit_InitializeHealth(arg0, MonsterInit_GetInitialHealth(arg0), firstLimit, secondLimit);

    if (Script_SeekToKeyword(0x58)) {
        arg0->base.experience = MonsterInit_ReadWord(0);
        arg0->base.fieldA1 = MonsterInit_ReadByte(0);
    }
    arg0->base.hudKind = Script_GetKeywordValue(0x4B, 2);
    identity = (s16)Script_GetKeywordValue(0x56, -1);
    if (identity < 0)
        identity = 0xFFFF;
    arg0->base.hudLabel = identity;
    if (Script_GetKeywordValue(0x48, 0))
        MonsterInit_SetStatusFlags(arg0, 0x800);
    if (Script_GetKeywordValue(0x4C, 0))
        MonsterInit_SetStatusFlags(arg0, 0x8000);

    SceneBody_Init(body, mode, &origin, 0, 4, arg0);
    rt = &group->homeRoute;
    if (MonsterInit_ReadRoute(arg0, group, rt)) {
        MonsterInit_SnapToRoute(&arg0->base.body.position, rt);
        MonsterInit_DrawablePosition(arg0);
        arg0->base.body.direction = Route_GetCurrentPointFacing(rt);
    }

    if (MonsterInit_TestMotionFlags(arg0, 0x200))
        TargetRegistry_RegisterActor(&group->common.motionTarget, body,
                                     SceneActorReaction_SetMotionMode);
    SceneBody_SetSprite(body, MonsterInit_GetDrawableKind(arg0) == 0 ? arg0->base.drawable : 0);
    if (MonsterInit_GetCategory(arg0) == 0x15)
        SceneBody_SetMovementProbe(body, arg0->base.movementProbe, 0x3C, 0x3C);
    else
        SceneBody_SetMovementProbe(body, arg0->base.movementProbe, 0x40, 0x40);

    group->common.bodyId = arg0->base.body.id;
    group->common.bodyPosition = &arg0->base.body.position;
}

static inline void VornInit_ReadPalette(struct ChaseActor *actor, u32 base, u32 alternate)
{
    s32 palette;
    actor->base.paletteOffset = Script_GetKeywordValue(0x43, 0);
    actor->base.basePaletteBank = base;
    actor->base.paletteAlternateBank = alternate;
    actor->base.alternateOffset = MonsterInit_GetPaletteOffset(actor) + base + 1;
    palette = MonsterInit_GetPaletteBase(actor) + MonsterInit_GetPaletteOffset(actor);
    if (MonsterInit_GetDrawableKind(actor) == 0) {
        struct SceneActorAnimationSequenceDrawable *drawable = actor->base.drawable;
        AnimData_SelectPaletteBank(&drawable->graphics, palette);
    } else {
        struct SceneActorAnimationTileDrawable *drawable = actor->base.drawable;
        drawable->tile.palette = (void *)(gPaletteBankData + (palette << 5));
    }
    if (MonsterInit_GetDrawableKind(actor) == 1)
        MonsterInit_SetWidgetScriptPalette((void *)(actor->base.drawable + 0x20),
                                           SceneActorRegistry_GetTotalLinks());
}

void Vorn_InitActorProfile(struct ChaseActor *p);

void SceneActor_InitContextColliders(struct ChaseActor *p);

s32 Vorn_OnUpdate(struct ChaseActor *s);

u16 Vorn_GetAnimationEvent(void *object);

void Vorn_UpdateIdleFacing(void *);

void Vorn_ResetStateEntry(void *);

void Vorn_BeginIdle(void *);

void Vorn_UpdateStaggerRecovery(void *);

void Vorn_UpdateDefeat(void *);

void Vorn_UpdateHiddenRecovery(struct ChaseActor *actor, s32 frame);

void SceneActorTarget_ResolvePendingObject(void);

void Vorn_OnReactionNoOp(void);

void SceneActorReaction_ResumeSavedTarget(void);

void SceneActor_ResetContextAnimation(struct Vorn *p);

void Vorn_SelectReactionControl(struct ChaseActor *a);

u8 Vorn_SelectHitRecovery(struct ChaseActor *actor);

void Vorn_OnAnimationCleanup(void);

void Vorn_BeginTargetPursuit(struct Vorn *actor);

u32 Vorn_OnRender(void *);

u32 Vorn_OnDestroy(u8 *);

static inline void VornInit_SetReactionTable(struct ChaseActor *actor, const void *table)
{
    MonsterInit_WriteDataPointer(&actor->base.commandTable.opaque, table);
}

static inline void VornInit_EnableInitialFlags(struct ChaseActor *actor)
{
    MonsterInit_SetTargetingFlags(&actor->base.tracking, 1);
    MonsterInit_SetBehaviorFlags(actor, 0x1600000);
    MonsterInit_SetStatusFlags(actor, 0x8000000);
}

static inline void VornInit_InstallCompletionCallbacks(struct ChaseActor *arg0)
{
    arg0->base.onMessage = SceneActorScript_OnCommand;
    arg0->base.update = (SceneActorResultCallback)Vorn_OnRender;
    arg0->base.destroy = (SceneActorResultCallback)Vorn_OnDestroy;
}

void Vorn_ReadDelayedScript(struct ChaseActor *actor);

void Vorn_InitStolenItem(struct Vorn *p);

void Vorn_InitActionCooldown(struct Vorn *);

void Vorn_InitTimedAction(struct Vorn *p);

void Vorn_ReadFleeDuration(struct Vorn *ctx);

void Vorn_ResetRecoveryMode(struct Vorn *);

void Vorn_InitMotionLimits(struct Vorn *p);

void Vorn_ReadHiddenStartOptions(struct Vorn *ctx);

void Vorn_InitAttackActionTable(struct ChaseActor *actor);

void Vorn_InitSpecialActionTable(struct ChaseActor *actor);

void Vorn_InitReactionActionTable(struct ChaseActor *actor);

void Vorn_InitActionTable(struct ChaseActor *actor);

void ActorShadow_Disable(void *);

s32 Vorn_TryRestorePatrolRoute(void *);

void Vorn_UpdateKnockback(void);

void SceneActorReaction_ResumeOrRunScript(void);

void Vorn_ResumeReactionRoute(void);

s32 Vorn_Init(void *object)
{
    struct Vorn *vorn = object;
    struct ChaseActor *actor = object;
    struct SceneActorChaseGroup *group = &vorn->chase.group;
    struct SceneActorBody *body = &vorn->chase.base.body;
    /* concession-ok(const-local): the ROM writes 0 to one stack word (sp+0x10) and passes it as the fixed CpuSet source for both 8-byte position clears; per-call CpuFill32 temporaries get separate slots, so the original declared this single fill word. */
    u32 zero;
    struct ContactPosition widgetOffset;
    u32 flag;
    s32 mode;

    VornInit_ResetFlags(vorn);
    SceneActorRegistry_SetObjectContext(actor, actor, 1, 1);
    MonsterInit_SetCategory(actor, MONSTER_CATEGORY_VORN);
    Vorn_InitActorProfile(actor);
    Vorn_ReadDelayedScript(actor);
    Vorn_InitStolenItem(actor);
    Vorn_InitActionCooldown(actor);
    Vorn_InitTimedAction(vorn);
    Vorn_ReadFleeDuration(actor);
    Vorn_ResetRecoveryMode(actor);
    Vorn_InitMotionLimits(vorn);
    Vorn_ReadHiddenStartOptions(actor);
    if (MonsterInit_GetDrawableKind(actor) == 0) {
        u8 *heap;
        actor->base.drawable = Heap_Alloc(sizeof(struct SceneActorAnimationSequenceDrawable));
        Memory_Clear(actor->base.drawable, sizeof(struct SceneActorAnimationSequenceDrawable));
        heap = MonsterInit_Drawable(actor);
        MonsterInit_InitializeSprite(heap, 0x3DB6, 0);
        if (MonsterInit_GetCategory(actor) == 0x11 || MonsterInit_GetCategory(actor) == 0x17)
            heap[7] = 1;
        actor->base.body.direction = 0;
    } else {
        u8 *heap;
        actor->base.drawable = Heap_Alloc(sizeof(struct SceneActorAnimationTileDrawable));
        Memory_Clear(actor->base.drawable, sizeof(struct SceneActorAnimationTileDrawable));
        heap = actor->base.drawable;
        MonsterInit_ClearPosition(&zero, &widgetOffset);
        MonsterInit_InitializeWidget(heap, 0xCB05, 0x3DB6, &widgetOffset);
        actor->base.animationIndex = 0xFF;
    }
    VornInit_InitializeBody(vorn, &zero);
    VornInit_ReadPalette(actor, 0x31B, 0x192);
    SceneActor_InitContextColliders(actor);
    MonsterInit_InstallSequenceCallbacks(
        actor, Vorn_OnUpdate, Vorn_GetAnimationEvent, Vorn_UpdateIdleFacing, Vorn_ResetStateEntry,
        Vorn_BeginIdle, (SceneActorAction)Vorn_UpdateHiddenRecovery, Vorn_UpdateStaggerRecovery,
        Vorn_UpdateDefeat, SceneActorReaction_OnEnemyDefault, Vorn_UpdateContactResponse,
        SceneActorTarget_ResolvePendingObject, SceneActorReaction_ResolvePlacementDamage,
        SceneActorPlacement_ResetStateThree);
    MonsterInit_InitializeGroupWithBounds(group, &vorn->routeProbe, &vorn->destination,
                                          Vorn_OnReactionNoOp, SceneActorReaction_ResumeSavedTarget,
                                          Vorn_TryRestorePatrolRoute, 0, 1, body);
    SceneActorMovement_ResolveRoutePosition(vorn);
    MonsterInit_SetRouteReset(actor, SceneActor_ResetContextAnimation);
    MonsterInit_SetReactionGate(actor, Vorn_SelectReactionControl);
    MonsterInit_SetContactCallback(actor, Vorn_SelectHitRecovery);
    VornInit_SetReactionTable(actor, sVornScriptCommands);
    group->contactControl = Vorn_UpdateKnockback;
    group->animationEndControl = SceneActorReaction_ResumeOrRunScript;
    group->responseCallback = Vorn_OnAnimationCleanup;
    group->routeRestoreCallback = Vorn_BeginTargetPursuit;
    group->releaseControl = Vorn_ResumeReactionRoute;
    actor->base.bounceTenths = 3;
    VornInit_EnableInitialFlags(actor);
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
        SceneActorChase_SetControl(actor, MonsterInit_GetStandingControl(actor), 0);
    }
    MonsterInit_InitializeRegion(actor);
    if (MonsterInit_TestMotionFlags(actor, 0x40))
        MonsterInit_MaskColliderFlags(&actor->base.colliderA, ~0x100);
    if (Script_GetKeywordValue(0x53, 0) || !MonsterInit_IsInCurrentRegion(actor))
        SceneActorPlacement_HideActor(actor, 0);
    SceneActorAnimation_SelectDirectionalEntry(&actor->base, 0);
    if (MonsterInit_GetDrawableKind(actor) == 0)
        DisplaySequence_Step(actor->base.drawable);
    else {
        struct SceneActorAnimationTileDrawable *drawable = actor->base.drawable;
        Anim_Step(&drawable->tile, drawable);
    }
    MonsterInit_ClearReceiver(actor);
    SceneActorRegistry_RegisterCategoryReceiver(actor);
    SceneActorBehavior_InstallCallbackTables(actor);
    Vorn_InitAttackActionTable(actor);
    Vorn_InitSpecialActionTable(actor);
    Vorn_InitReactionActionTable(actor);
    Vorn_InitActionTable(actor);
    MonsterInit_SaveControl(MonsterInit_SavedControlOf(actor), actor);

    flag = vorn->startHidden;
    if (flag == 1) {
        ActorStatus_SetDrawableFlags(actor, flag);
        ActorShadow_Disable(actor->base.shadow);
        MonsterInit_SetState(actor, 3, 0, 0);
        SceneActorChase_SetControl(actor, actor->base.onHidden, 0xC);
    } else if ((mode = Script_GetKeywordValue(0x54, 0)) != 0) {
        if (mode == 1)
            vorn->axis = 0;
        else
            vorn->axis = 1;
        VornInit_BeginBehavior(actor, 0x12);
        SceneActorChase_SetControl(actor, actor->base.onStanding, 0);
        MonsterInit_SetMotionControl(actor, Vorn_UpdateSideStep, 0x26);
    }
    VornInit_InstallCompletionCallbacks(actor);
    if (!SceneActorRegistry_LinkActor(actor))
        return -1;
    return 0;
}

s32 Vorn_Init(void *object);

void Heap_Free(void *);

void Vorn_Create(void)
{
    struct Vorn *p = Heap_Alloc(sizeof(*p));
    if (p != 0) {
        Memory_Clear(p, sizeof(*p));
        if (Vorn_Init(p) < 0) {
            Vorn_OnDestroy((u8 *)p);
            Heap_Free(p);
        }
    }
}

static inline u8 Test_HasActiveResponse(struct Vorn *actor, u32 mask)
{
    if (actor->runFlags & mask)
        return 1;
    return 0;
}

// confidence=low: reports whether a response flag or nonnegative response distance is present.

u8 Vorn_HasStolenItem(struct Vorn *context)
{
    if (!Test_HasActiveResponse(context, VORN_RUN_WITH_ITEM) && context->stolenSlot < 0)
        return 0;
    return 1;
}
