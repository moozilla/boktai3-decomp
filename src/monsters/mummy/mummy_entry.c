#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/actor/scene_actor_defeat_rewards.h"
#include "scene/actor/scene_actor_action.h"
#include "global.h"
#include "scene/actor/scene_actor_damage_flash.h"
#include "scene/actor/scene_actor_drawable_flags.h"
#include "scene/actor/scene_actor_reaction.h"
#include "scene/motion/scene_actor_availability.h"
#include "npc/manager/scene_actor_animation.h"
#include "scene/motion/scene_actor_chase_reaction.h"
#include "scene/collision/scene_actor_delayed_response.h"
#include "engine/video/display_sequence.h"
#include "scene/motion/scene_actor_displacement.h"
#include "scene/motion/scene_actor_stagger.h"
#include "effects/particles/spark_particle.h"
#include "script/script_utility.h"
#include "engine/engine.h"
#include "scene/actor/scene_actor_part_burst.h"
#include "scene/motion/scene_actor_chase.h"
#include "scene/collision/scene_actor_stimulus.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "debug.h"
#include "monsters/mummy/mummy.h"
#include "scene/motion/scene_actor_turn.h"
#include "scene/actor/scene_actor_reset.h"
#include "scene/motion/scene_actor_chase_direct_arrival.h"
#include "scene/motion/scene_actor_cardinal_path.h"
#include "scene/motion/scene_actor_terrain.h"
#include "player/player.h"
#include "scene/motion/scene_actor_straight_route.h"
#include "scene/collision/scene_actor_contacts.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/areas/area_effect_link.h"
#include "engine/video/render.h"
#include "engine/runtime.h"
#include "scene/motion/scene_actor_adjacent_cell.h"
#include "engine/ram.h"
#include "scene/actor/scene_actor_control_motion.h"
#include "engine/video/display_sequence_inline.h"
#include "scene/actor/scene_actor_registry.h"
#include "engine/engine_globals.h"
#include "monsters/scene_actor_init_primitives.h"
#include "monsters/scene_actor_init_group.h"
#include "scene/actor/scene_actor_init_dispatch.h"
#include "monsters/scene_actor_init_graphics.h"
#include "monsters/scene_actor_init_body.h"
#include "scene/collision/scene_actor_contact_response.h"
#include "engine/word_flags.h"
#include "engine/math/movement_curve.h"
#include "scene/collision/scene_actor_damage_visibility.h"
#include "bosses/vanargand/vanargand_parts.h"

void SceneActorAnimation_SelectDirectionalEntry(struct RoomActor *, s32);

void Mummy_UpdateFindPause(struct ChaseActor *actor, s32 frame)
{
    if (SceneActorReaction_TakePrepared(actor)) {
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, MUMMY_ANIM_IDLE);
        actor->base.restart = 0;
    }
    if (frame > 0x10 && actor->base.restart && actor->base.stepDone != 1) {
        actor->base.stepDone = 1;
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, MUMMY_ANIM_IDLE);
    }
}

void SceneActor_FacePositionXZ(void *, s32, s32);

void Mummy_ResumeSavedTarget(struct ChaseActor *actor, s32 frame)
{
    struct DisplaySequenceState *anim =
        &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence;
    if (SceneActorReaction_TakePrepared(actor)) {
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, MUMMY_ANIM_IDLE);
        actor->base.restart = 0;
    }
    if (frame > 42) {
        struct SceneActorChaseGroup *group = &actor->group;
        u16 blocked;
        if (!actor->base.restart) {
            return;
        }
        actor->base.stepDone = 1;
        SceneActor_FacePositionXZ(&actor->base.body.id,
                                  ((struct ChaseRouteProbe *)group->route)->destination.x,
                                  ((struct ChaseRouteProbe *)group->route)->destination.z);
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, MUMMY_ANIM_IDLE);
        blocked = SceneActorChase_QueryMotionFlags(actor, 0x80);
        if (blocked) {
            SceneActorChase_SetControl(actor, group->common.gate.control, 0x25);
            SceneActorChase_SetBehavior(actor, MUMMY_ACTION_PROBE_NAVIGATION);
            group->destination->pad = 1;
            SceneActorChase_GroupSetFlags(group, 4);
        } else {
            SceneActorChase_SetBehavior(actor, MUMMY_ACTION_ROUTE_COMPLETION);
            SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
            group->destination->pad = blocked;
            actor->base.animationDurationScale = Div(64, 3);
            SceneActorChase_SetActorFlags(actor, 16);
        }
    } else if (anim->index == 2) {
        u16 frame = anim->elapsed;
        if (anim->duration ? frame == anim->duration - 1 : !frame)
            anim->elapsed = 0;
    }
}

// confidence=low: hidden recovery disables the shadow and waits to enter revival.

static inline void Mummy_GetDirectionVariant(struct ChaseActor *actor, u8 *variant, u8 *mirror)
{
    s32 quadrant = SceneActorTurn_Cardinal(actor->base.body.direction);
    if (quadrant > 1) {
        *mirror = 1;
        *variant = 3 - quadrant;
    } else {
        *mirror = 0;
        *variant = quadrant;
    }
}

static inline void Mummy_SelectAnimation(struct ChaseActor *actor, u32 selection, u32 variant,
                                         u32 flags)
{
    u32 force;
    u8 *restart;
    if (flags & 0x10) {
        force = 0x10;
        flags &= ~0x10;
    } else
        force = 0;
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
            if (flags == 1 && (tile->flags & 4))
                return;
            if (flags == 0 && !(tile->flags & 4))
                return;
        }
        *savedSelection = selection;
        {
            u32 mode;
            if (flags & 4)
                mode = 6;
            else
                mode = 4;
            Anim_SetKeyframes(
                &((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile,
                actor->base.drawable, (u16)selection, 2, (u16)mode);
            flags &= 1;
            if (flags)
                tile->flags |= 4;
            else
                tile->flags &= ~4;
        }
    }
    *restart = 0;
}

void Mummy_UpdateRevival(void *);

void Mummy_UpdateHiddenRecovery(struct ChaseActor *actor, s32 frame)
{
    u32 queued;
    ActorStatus_SetDrawableFlags(actor, 1);
    queued = SceneActorReaction_TakePrepared(actor);
    if (queued) {
        ActorShadow_Disable(actor->base.shadow);
    } else if (frame > 0x1A) {
        u8 directionVariant, mirror;
        Mummy_GetDirectionVariant(actor, &directionVariant, &mirror);
        Mummy_SelectAnimation(actor, 8, directionVariant, mirror | 4);
        SceneActorChase_SetControl(actor, Mummy_UpdateRevival, 13);
    } else
        actor->base.restart = queued;
}

void ActorShadow_Enable(void *);

void Mummy_ResetRevivalMotion(struct ChaseActor *actor);

void SceneActorPalette_ClearCompletedTransitions(void);

static inline u8 peek_flag(struct ChaseActor *actor)
{
    return actor->base.restart;
}

void Mummy_UpdateRevival(void *object)
{
    struct ChaseActor *actor = object;
    s32 n;
    if (SceneActorReaction_TakePrepared(actor)) {
        ActorShadow_Enable(actor->base.shadow);
        ActorStatus_ClearDrawableFlags(actor, 1);
        SceneActorReaction_BeginRevival(&actor->base, 1);
    }
    if (!peek_flag(actor))
        return;
    Mummy_ResetRevivalMotion(actor);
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

void Mummy_UpdateDeath(struct ChaseActor *actor, s32 frame);

void Mummy_UpdateDowned(struct ChaseActor *actor, s32 frame)
{
    struct SceneActorAnimationSequenceDrawable *drawable = actor->base.drawable;
    struct DisplaySequenceState *sequence = &drawable->sequence;
    struct SceneActorChaseGroup *group = &actor->group;
    u32 mask;
    if (SceneActorReaction_TakePrepared(actor)) {
        u32 test;
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, MUMMY_ANIM_COLLAPSE);
        test = 2;
        test &= actor->base.motionFlags;
        if (test == 0) {
            test = 1;
            test |= actor->base.motionFlags;
            actor->base.motionFlags = test;
        }
    }
    if (Mod(frame, 60) == 0) {
        SceneActorAttachment_ReplaceResponseSlot(actor, 2, 0, actor->base.category);
    }
    if ((s16)group->field5C6 <= 0) {
        mask = 0x1000;
        if (!(actor->base.statusFlags & mask)) {
            SceneActorChase_SetControl(actor, Mummy_UpdateDeath, 6);
            return;
        }
    }
    if (sequence->index == 2)
        sequence->elapsed = 0;
}

/* Mummy poses after dying before signaling that the control finished. */

void Mummy_UpdateDeath(struct ChaseActor *actor, s32 frame)
{
    if (SceneActorReaction_TakePrepared(actor)) {
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, MUMMY_ANIM_DOWNED_END);
        SceneActorChase_ClearBits(&actor->base.motionFlags, 1);
    }
    if (frame == 40)
        SceneActorChase_SetReactionFlags(actor, 0x10);
    if (actor->base.restart) {
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, MUMMY_ANIM_IDLE);
        if (frame > 60)
            actor->base.stepDone = 1;
    }
}

/* This class's own copies of the shared chase inlines it compiles differently. */

static inline s32 Mummy_CellAt(struct ContactPosition *position)
{
    return SceneActorChase_CellIndex(position->x >> 8, position->z >> 8);
}

static inline u32 Mummy_Height(struct ContactPosition *position)
{
    return SceneActorChase_HeightAt(Mummy_CellAt(position), position);
}

static inline void Mummy_SnapToRoute(struct ContactPosition *position,
                                     struct SceneActorRegistryRoute *route)
{
    position->x = route->point->x;
    position->z = route->point->z;
    position->y = Mummy_Height(position);
}

static inline struct SceneActorChaseFlags16 *Mummy_BeginRecovery(struct ChaseActor *actor, u16 bits)
{
    struct SceneActorChaseFlags16 *flags = (void *)&actor->base.reactionFlags;
    SceneActorChase_SetFlagComponent(flags, bits);
    return flags;
}

void Mummy_ResumeRouteAfterRecovery(struct ChaseActor *actor, s32 frame)
{
    struct DisplaySequenceState *sequence =
        &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence;
    struct SceneActorChaseFlags16 *reactionFlags;
    SceneActorReaction_TakePrepared(actor);
    reactionFlags = Mummy_BeginRecovery(actor, 0x10);
    if ((((frame <= 0x11) && (!sequence->index)) &&
         (sequence->elapsed == (sequence->duration != 0))) &&
        (sequence->duration != 1))
        sequence->elapsed = 0;
    if (actor->base.restart) {
        struct SceneActorChaseGroup *group = &actor->group;
        actor->base.stepDone = 1;
        if (SceneActorChase_QueryMotionFlags(actor, 2)) {
            SceneActorChase_SetState(actor, 3, 0, 0);
            SceneActorChase_SetControl(actor, actor->group.contactControl, 7);
            SceneActorChase_ClearFlagComponent(reactionFlags, 0x983);
            return;
        }
        if (SceneActorChase_QueryMotionFlags(actor, 0x80)) {
            SceneActorAnimation_SelectDirectionalEntry(&actor->base, MUMMY_ANIM_IDLE);
            SceneActorChase_SetBehavior(actor, MUMMY_ACTION_RESUME_DELAYED_ROUTE);
            SceneActorChase_SetControl(actor, group->common.gate.control, 0x25);
            return;
        }
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, MUMMY_ANIM_IDLE);
        SceneActorChase_SetState(actor, 3, 1, 0);
        SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAfterDelay, 0xE);
        SceneActorDelay_Prepare(&group->response, actor->base.onAlternateEntry, 7, 0x28);
        SceneActorChase_SetActorFlags(actor, 0x10);
        Mummy_SnapToRoute(actor->group.destination, &actor->group.homeRoute);
        if (!SceneActorChase_TryRoute(actor, group->route, &actor->base.body.position,
                                      group->destination)) {
            SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0);
            SceneActorChase_SetState(actor, 3, 0, 0);
        } else
            group->destination->pad = 1;
    }
}

/* This class's own copies of the shared chase inlines it compiles differently. */

static inline void Mummy_SaveControl(struct SceneActorChaseSavedControl *packet, void *object)
{
    struct ChaseActor *actor = object;
    packet->control = actor->base.target;
    packet->kind = actor->base.controlKind;
    packet->state = actor->base.state;
    packet->phase = actor->base.phase;
    packet->behavior = actor->base.behavior;
}

static inline s32 Mummy_MapWidth(struct EngineMap *map)
{
    return ((struct SceneActorChaseTerrainGrid *)map->cells)->width;
}

static inline u8 Mummy_RouteCount(struct SceneActorChaseRouteSelection *route)
{
    return route->points->count;
}

static inline void Mummy_ChooseRoute(struct ChaseActor *actor)
{
    struct SceneActorChaseRouteSelection *route = actor->base.body.currentRoute;
    u8 choice;
    {
        u32 index = (gRandomIndex + 1) & 1023;
        s32 value;
        gRandomIndex = index;
        index *= 2;
        value = *(const u16 *)(0x0203B400 + index);
        value >>= 3;
        choice = Mod(value, Mummy_RouteCount(route));
    }
    if (choice == route->index)
        choice = Mod(choice + 1, Mummy_RouteCount(route));
    route->index = choice;
    route->phase = 0;
    {
        u8 *base = gTerrainMap->routes;
        base += route->points->offset;
        route->current = base + route->index * 8;
    }
}

static inline u8 Mummy_TryRoute(struct ChaseActor *actor, void *route,
                                struct ContactPosition *position, struct ContactPosition *target)
{
    s32 result;
    if (!Nav_IsPositionInMesh(route, position, target)) {
        SceneActorChase_ClearBits((&(actor)->base.motionFlags), 0x200);
        return 0;
    } else {
        result = Terrain_ApplyBlocked(route, position, target);
        if (result) {
            if (result != 2)
                Memory_Clear((&(actor)->base.body.motion), 8);
            return 1;
        } else {
            SceneActorChase_ClearBits((&(actor)->base.motionFlags), 0x200);
            return 0;
        }
    }
}

static inline void Mummy_BeginTurn(void *obj, u32 saved, const u16 *randomSamples)
{
    struct ChaseActor *actor = obj;
    struct SceneActorChaseGroup *group = SceneActorChase_GroupOf(obj);
    if (!SceneActorChase_MotionFlags(actor, 0x400) &&
        !SceneActorChase_TestField((u16 *)&group->common.gate.flags, 4)) {
        group->turn.direction =
            SceneActorChase_RandomDirectionExcept(actor->base.body.direction, randomSamples);
        Mummy_SaveControl(&group->response.saved, actor);
        group->turn.savedDirection = saved;
        SceneActorChase_SetControl(actor, group->turnControl, 0x1B);
        SceneActorChase_SetState(actor, 3, 1, 0);
        group->turn.turnsRemaining = 6;
    }
}

void SceneActorMovement_ResolveRoutePosition(void *);

void Mummy_ResumeRouteAfterRecovery(struct ChaseActor *, s32);

/* Ease recoil displacement, then select route or pursuit recovery. */

void Mummy_UpdateDisplacementRecovery(struct ChaseActor *actor, s32 frame)
{
    struct DisplaySequenceState *animation =
        &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence;
    struct SceneActorChaseGroup *group;
    if (SceneActorReaction_TakePrepared(actor)) {
        actor->base.secondaryMotion.x =
            SceneActorDisplacement_Quarter(actor->base.secondaryMotion.x);
        actor->base.secondaryMotion.z =
            SceneActorDisplacement_Quarter(actor->base.secondaryMotion.z);
        SceneActorStagger_BeginRecoil(actor, 0x12A, 0xFD);
    }
    SceneActorStagger_EnableMovementEffects(actor);
    if (frame <= 17 && animation->index == 0 && animation->elapsed == (animation->duration != 0) &&
        animation->duration != 1)
        animation->elapsed = 0;
    SceneActorStagger_UpdateSparks(actor, frame);
    if (!SceneActorDisplacement_Step(&actor->base) || !actor->base.restart)
        return;
    group = &actor->group;
    actor->base.stepDone = 1;
    ActorStatus_ClearMotionFlags(actor, 0x120);
    SceneActorChase_ClearActorFlags(actor, 0x80);
    if (SceneActorChase_QueryMotionFlagComponent(actor, 0x10)) {
        Mummy_ChooseRoute(actor);
        SceneActorMovement_ResolveRoutePosition(actor);
        SceneActorChase_SetBehavior(actor, MUMMY_ACTION_ROUTE_APPROACH);
        SceneActorChase_SetControl(actor, group->routeChoiceControl, 0x13);
        ActorStatus_ClearMotionFlags(actor, 8);
        return;
    }
    if (actor->base.hitReactionFlags & 0x80000) {
        SceneActorChase_SetReactionFlags(actor, 2);
        return;
    }
    if (SceneActorChase_QueryMotionFlagComponent(actor, 8)) {
        SceneActorChase_SetState(actor, 3, 0, 0);
        SceneActorChase_SetControl(actor, Mummy_ResumeRouteAfterRecovery, 0x14);
        ActorStatus_ClearMotionFlags(actor, 8);
        actor->base.animationDurationScale = 64;
        return;
    }
    if (SceneActorChase_QueryMotionFlagComponent(actor, 0x80)) {
        SceneActorChase_SetActorFlags(actor, 0x80);
        SceneActorChase_TrackPlayer(actor);
        if (!SceneActorChase_Arrive(actor) &&
            !Mummy_TryRoute(actor, group->route, &actor->base.body.position,
                            &actor->base.tracking.target->position)) {
            Callback_InvokeActor(actor, group->fallback);
            return;
        }
        SceneActorChase_SetFlagComponent((struct SceneActorChaseFlags16 *)&group->common.gate.flags,
                                         4);
        SceneActorChase_SetControl(actor, group->common.gate.control, 0x1A);
        SceneActorChase_SetBehavior(actor, MUMMY_ACTION_PROBE_NAVIGATION);
        return;
    }
    SceneActorChase_SetActorFlags(actor, 0x10);
    group->destination->pad = 0;
    SceneActorChase_TrackPlayer(actor);
    if (!SceneActorChase_Arrive(actor) &&
        !Mummy_TryRoute(actor, group->route, &actor->base.body.position,
                        &actor->base.tracking.target->position)) {
        Callback_InvokeActor(actor, group->fallback);
        return;
    }
    SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
    SceneActorChase_SetBehavior(actor, MUMMY_ACTION_ROUTE_COMPLETION);
    actor->base.animationDurationScale = Div(64, 3);
}

// confidence=low: defeat control emits effects, runs scripts, and returns the actor to idle.

void SceneActorMovement_UpdateAirborne(void *);

void SceneActorMovement_UpdateHeight(void *);

void Mummy_SpawnDefeatExplosions(struct ChaseActor *emitter);

void SceneStimulus_AddUntagged(s32, s32, s32, s32, s32);

/* Mummy defeat: hides the drawable, emits defeat effects, runs the script and returns to idle. */

void SceneActorEffects_AdvanceSteps(void *, s32);

void *Bestiary_GetEntryForActor(u32, u32);

void Bestiary_UnlockEntry(void *);

void SceneActorBehavior_CallDropScript(void *);

void SceneActorPlacement_PlayCategoryEventSound(void *);

static inline u32 Mummy_MotionFlags(struct ChaseActor *actor, u32 maskInput)
{
    u32 mask = maskInput;
    return actor->base.motionFlags & mask;
}

static inline u32 Mummy_ActorFlags(struct ChaseActor *actor, u32 maskInput)
{
    u32 mask = maskInput;
    return actor->base.behaviorFlags & mask;
}

static inline u32 Mummy_DisplayFlags(struct ChaseActor *actor, u32 maskInput)
{
    u32 mask = maskInput;
    return actor->base.statusFlags & mask;
}

static inline u32 Random4(void)
{
    u32 index = (gRandomIndex + 1) & 1023;
    u32 v;
    gRandomIndex = index;
    index *= 2;
    v = *(const u16 *)((u32)((const u16 *)RANDOM_TABLE_ADDR) + index);
    v &= 3;
    return v + 1;
}

static inline void Mummy_SetPaletteTimer(struct ChaseActor *actor, u32 frames)
{
    actor->base.paletteTimer = frames;
}

void Mummy_UpdateDefeat(struct ChaseActor *actor, s32 frame)
{
    s32 values[8];
    struct ContactPackedVector rangeA;
    struct ContactPackedVector rangeB;
    struct ScriptUtilityArguments arguments;
    struct SceneActorAnimationSequenceDrawable *drawable = actor->base.drawable;
    struct DisplaySequenceState *anim = &drawable->sequence;
    u16 script;
    u16 *motionFlags;
    struct ContactCollider *collider;
    struct SceneActorRegistryControl *control;
    u32 test;
    const u16 *table;
    if (SceneActorReaction_TakePrepared(actor)) {
        struct SceneActorChaseGroup *group = &actor->group;
        if (!Mummy_DisplayFlags(actor, 0x20000))
            ActorStatus_ClearDrawableFlags(actor, 1);
        control = &group->common.control;
        SceneActorChase_ClearWordFlags(&actor->base.behaviorFlags, 0x141C0);
        control->targetId = 0;
        control->field14 = 0;
        control->timer = 0;
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, MUMMY_ANIM_DEFEAT);
        actor->base.restart = 0;
        Mummy_SetPaletteTimer(actor, 0x20);
        SceneActorAttachment_ReplaceResponseSlot(actor, 0, 127, 0);
        SceneActorAttachment_ReplaceResponseSlot(actor, 1, 127, 0);
        SceneActorAttachment_ReplaceResponseSlot(actor, 3, 127, 0);
        SceneActorEffects_AdvanceSteps(actor, 4);
        collider = &actor->base.colliderA;
        actor->base.colliderA.responseValue = 0;
        SceneActorPlacement_PlayCategoryEventSound(actor);
        if (Mummy_MotionFlags(actor, 8))
            Sound_PlaySong(0x12A);
        collider->flags |= 4;
    }
    if (Mod(frame, 12) == 0 && Mummy_MotionFlags(actor, 8)) {
        rangeA.x = 60;
        rangeA.y = 60;
        rangeA.z = 40;
        SparkParticle_Spawn(&actor->base.body.position, Random4(),
                            (const struct ContactPosition *)&rangeA,
                            actor->base.body.direction + 128, 10, 8, 2, 2);
    }
    if (frame <= 0x22)
        anim->elapsed = 0;
    SceneActorMovement_UpdateAirborne(actor);
    SceneActorMovement_UpdateHeight(actor);
    if (!actor->base.restart)
        return;
    actor->base.stepDone = 1;
    test = Mummy_ActorFlags(actor, 0x400);
    motionFlags = &actor->base.motionFlags;
    if (!test) {
        u8 category;
        if (!SceneActorTurn_Flags(motionFlags, 0xA007)) {
            Mummy_SpawnDefeatExplosions(actor);
            SceneStimulus_AddUntagged(actor->base.body.position.x, actor->base.body.position.z,
                                      0x400, 0, 1);
        } else {
            rangeB.x = 80;
            rangeB.y = 60;
            rangeB.z = 60;
            table = gRandomTable;
            SCENE_ACTOR_SPAWN_DEFEAT_SPARK_RING(actor, (const struct ContactPosition *)&rangeB,
                                                table, 32);
            SCENE_ACTOR_SPAWN_DEFEAT_SPARK_RING(actor, (const struct ContactPosition *)&rangeB,
                                                table, 64);
            SCENE_ACTOR_SPAWN_DEFEAT_SPARK_RING(actor, (const struct ContactPosition *)&rangeB,
                                                table, 94);
            SCENE_ACTOR_SPAWN_DEFEAT_SPARK_RING(actor, (const struct ContactPosition *)&rangeB,
                                                table, 128);
            SCENE_ACTOR_SPAWN_DEFEAT_SPARK_RING(actor, (const struct ContactPosition *)&rangeB,
                                                table, 196);
            SCENE_ACTOR_SPAWN_DEFEAT_SPARK_RING(actor, (const struct ContactPosition *)&rangeB,
                                                table, 240);
            category = actor->base.category;
            if (category == 4 || category == 1 || category == 5 || category == 7 || category == 6 ||
                category == 0x18 || category == 0x19)
                Sound_PlaySong(0xE5);
        }
    }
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
    if (!SceneActorChase_FlagComponentBits((void *)motionFlags, 0x4000) &&
        (u32)(actor->base.category - 11) > 2)
        Bestiary_UnlockEntry(
            Bestiary_GetEntryForActor(actor->base.category, actor->base.paletteOffset));
    actor->base.attachmentTimer = 0;
    SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
    SceneActorChase_SelectState(actor, 1, 0, 2);
    SceneActorChase_ResetStateEntry(actor);
    ActorStatus_SetDrawableFlags(actor, 1);
    ActorShadow_Disable(actor->base.shadow);
}

/* Mummy_UpdatePlayerRoute (control MUMMY_CONTROL_PLAYER_ROUTE, after a bomb throw): stand until
 * bombWait runs out (the bombs went off), unless a bomb lies close (Mummy_TryDodgeBomb), then take
 * up the pursuit again (the shared Arrive copy below). */

static inline void SetHalf(u16 *field, u32 bits)
{
    s16 mask = bits;
    mask |= *field;
    *field = mask;
}

static inline u32 ClearWordValue(u32 *field, u32 bits)
{
    return *field & ~bits;
}

static inline u16 MotionFlags(struct ChaseActor *actor, u32 mask)
{
    u16 *field = &actor->base.motionFlags;
    u32 value = *field;
    return value & mask;
}

static inline void Turn(u8 saved, void *ctx, const u16 *randomSamples)
{
    struct ChaseActor *actor = ctx;
    struct SceneActorChaseGroup *group = &actor->group;
    {
        u32 mask = 0x400;
        if (actor->base.motionFlags & mask)
            return;
    }
    if (SceneActorChase_TestField((u16 *)&group->common.gate.flags, 4))
        return;
    group->turn.direction =
        SceneActorChase_RandomDirectionExcept(actor->base.body.direction, randomSamples);
    {
        struct SceneActorChaseSavedControl *save = &group->response.saved;
        save->control = actor->base.target;
        save->kind = actor->base.controlKind;
        save->state = actor->base.state;
        save->phase = actor->base.phase;
        save->behavior = actor->base.behavior;
    }
    group->turn.savedDirection = saved;
    SceneActorChase_SetControl(actor, group->turnControl, 0x1B);
    Chase_SetState(actor, 3, 1, 0);
    group->turn.turnsRemaining = 6;
}

static inline u8 Arrive(void *obj)
{
    struct ContactPosition target;
    struct ChaseActor *actor = obj;
    struct SceneActorChaseGroup *group = &actor->group;
    struct SceneActorChaseTarget **slot = &actor->base.tracking.target;
    s32 cell;
    s32 player;
    const u16 *randomSamples = gRandomTable;
    Chase_SnapToRoute(actor->group.destination, (u8 *)&group->homeRoute);
    if (Chase_Test(gEngineFlags, 0x4800)) {
        struct SceneActorChaseTarget *t = *slot;
        if (!t)
            goto invoke;
        player = SceneActorChase_PlayerSlot(t);
        if (player < 0) {
            goto invoke;
        }
        cell = ((struct SceneActorChasePlayerCell *)gPlayers[player]->body.movementProbe)->index;
    } else {
        struct SceneActorChaseTarget *t = *slot;
        cell = Chase_CellIndex(t->position.x >> 8, t->position.z >> 8);
        player = 0;
    }
    if (cell != actor->base.terrainCell && !Chase_Bits32(&gPlayers[player]->statusFlags, 0x20000))
        goto reroute;
    if (MotionFlags(actor, 0x400))
        return 0;
    {
        struct ChaseFlags40 *flags = (void *)&group->common.gate.flags;
        s32 mask = ~4;
        flags->bits = mask & flags->bits;
    }
    if (MotionFlags(actor, 0x80)) {
        SceneActorChase_SetControl(actor, group->common.gate.control, 0x1A);
        Chase_SetBehavior(actor, MUMMY_ACTION_PROBE_NAVIGATION);
    } else {
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        Chase_SetBehavior(actor, MUMMY_ACTION_CONTACT_RECOVERY);
        Chase_SnapToRoute(group->destination, (u8 *)&group->homeRoute);
        (group->destination)->y =
            Chase_HeightAt(Chase_CellAt(group->destination), group->destination);
        (group->destination)->pad = 0;
    }
    {
        u8 saved = actor->base.body.direction;
        Turn(saved, obj, randomSamples);
    }
    SceneActorTerrain_RequestRetreatRoute(obj);
    actor->base.animationDurationScale = 0x20;
    return 0;
reroute: {
    struct ContactPosition *targetPointer = &target;
    s32 x = Mod(cell, *(s16 *)(gTerrainMap->cells + 4));
    s32 z = Div(cell, *(s16 *)(gTerrainMap->cells + 4));
    u8 *data;
    targetPointer->x = (x << 8) + 0x80;
    data = TerrainModifiers_FindCellOverride(cell, 1);
    if (data)
        data += 4;
    else
        data = gTerrainMap->cells + (cell * 4 + 12);
    targetPointer->y = (*data & 15) << 8;
    targetPointer->z = (z << 8) + 0x80;
    if (Chase_TryRoute(obj, group->route, &actor->base.body.position, &target))
        goto moved;
    goto invoke;
}
invoke:
    Callback_InvokeActor(actor, group->fallback);
    return 0;
moved:
    return 1;
}

u8 Mummy_TryDodgeBomb(struct ChaseActor *);

void Mummy_UpdatePlayerRoute(struct ChaseActor *actor)
{
    struct Mummy *body = actor->base.context;
    struct SceneActorChaseGroup *group = &actor->group;
    struct ChaseFlags40 *field;
    s32 mask;
    if (SceneActorReaction_TakePrepared(actor)) {
        u32 mask;
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, MUMMY_ANIM_IDLE);
        mask = 4;
        actor->base.statusFlags |= mask;
    }
    if (Mummy_TryDodgeBomb(actor))
        Chase_SetBehavior(actor, MUMMY_ACTION_FOLLOW_PLAYER_ROUTE);
    if (actor->base.behavior == MUMMY_ACTION_FOLLOW_PLAYER_ROUTE)
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, MUMMY_ANIM_WALK);
    else if (actor->base.behavior == MUMMY_ACTION_STAND_ON_PLAYER_ROUTE)
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, MUMMY_ANIM_IDLE);
    actor->base.animationDurationScale = 32;
    if (!body->bombWait) {
        SceneActorChase_TrackPlayer(actor);
        SetHalf(&group->common.gate.flags, 4);
        actor->base.statusFlags = ClearWordValue(&actor->base.statusFlags, 4);
        field = (void *)&body->flags;
        mask = ~MUMMY_FLAG_BUSY_ROUTE;
        field->bits = mask & field->bits;
        if (Arrive(actor)) {
            SceneActorChase_SetControl(actor, group->common.gate.control, 0x25);
            Chase_SetBehavior(actor, MUMMY_ACTION_PROBE_NAVIGATION);
        }
    } else
        actor->base.stateTimer++;
}

/* The group fallback: look for a stimulus (a noise) overlapping the Mummy. Unless a stimulus is
 * already being followed (control.timer, 180 frames), start investigating it
 * (MUMMY_FLAG_INVESTIGATING), then target a player pressed against a wall nearby
 * (Mummy_TryTargetPlayerOnWall) or walk to the stimulus cell. */

u8 SceneStimulus_FindOverlap(s16, s16, u16, u8, u16);

void SceneActorPosition_ResolveTaggedPosition(void *, void *, void *, s8);

u8 Mummy_TryTargetPlayerOnWall(struct ChaseActor *, struct ContactPosition *, u32);

void SceneGrid_SnapPositionToCellCenter(struct ContactPosition *, u32);

void SceneActorAttachment_RetargetNearestPlayer(void *, void *);

static inline u8 Mummy_TryRoute_defeat(u16 *flags, u32 mask, void *route,
                                       struct ContactPosition *from, struct ContactPosition *to)
{
    s32 result = Nav_IsPositionInMesh(route, from, to);
    if (!result) {
        *flags &= ~mask;
        return 0;
    }
    result = Terrain_ApplyBlocked(route, from, to);
    if (result) {
        if (result != 2)
            Memory_Clear(from + 1, 8);
        return 1;
    }
    *flags &= ~mask;
    return 0;
}

static inline u16 ActorHalfBits(struct ChaseActor *a, u32 mask)
{
    u16 value = a->base.motionFlags;
    value &= mask;
    return value;
}

static inline u32 ClearActivity(u32 *flags, u32 mask)
{
    u32 value = *flags;
    value &= mask;
    *flags = value;
    return value;
}

static inline u8 Mummy_ShouldSkipStimulus(u8 *object)
{
    struct ChaseActor *a = (void *)object;
    u32 motion;
    motion = ClearActivity(&a->base.statusFlags, 0xFEFFFFFF);
    if (!SceneActorTurn_ActorFlags(a, 0x200000))
        return 1;
    if (motion & 4)
        return 1;
    if ((a->base.behaviorFlags & 0x100) || ActorHalfBits(a, 0xE13F) ||
        SceneActorChase_TrackingFlags(&a->base.tracking, 16))
        return 1;
    if (((struct ChaseActor *)object)->base.hitLockTimer)
        return 1;
    {
        u16 *timer = &((struct ChaseActor *)object)->base.colliderA.responseValue;
        object = (u8 *)timer;
        if (*timer)
            return 1;
    }
    return 0;
}

u32 Mummy_TryStimulusRoute(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group;
    struct Mummy *body;
    s8 tag;
    u32 started;
    u16 *motionFlags;
    if (Mummy_ShouldSkipStimulus((u8 *)actor)) {
        return 0;
    }
    group = &actor->group;
    group->common.control.mode = 0;
    started = 0;
    body = actor->base.context;
    tag = SceneStimulus_FindOverlap(actor->base.body.position.x, actor->base.body.position.z,
                                    group->common.control.radius, group->common.control.active,
                                    (u16)actor->base.body.id);
    if (tag < 0)
        goto failed;
    if (!group->common.control.timer) {
        group->common.control.timer = 180;
        SceneActorChase_SetControl(actor, group->common.field43C, 9);
        SceneActorChase_SetBehavior(actor, MUMMY_ACTION_CONTACT_WAIT);
        {
            u32 mask = MUMMY_FLAG_INVESTIGATING;
            body->flags = mask | (body->flags);
        }
        started = 1;
    }
    if (SceneActorStimulus_CaptureMotionFlags(actor, 0x80, &motionFlags)) {
        SceneActorStimulus_ExtendGate(actor);
    }
    SceneActorPosition_ResolveTaggedPosition(&group->common.control, &actor->base.body.id,
                                             group->route, tag);
    if (Mummy_TryTargetPlayerOnWall(actor, &group->common.control.targetPosition,
                                        group->common.control.targetId))
        return 1;
    SceneActorChase_SnapToRoute(group->destination, &group->homeRoute);
    group->destination->y = actor->base.body.position.y;
    group->destination->pad = 0;
    SceneGrid_SnapPositionToCellCenter(&group->common.control.targetPosition,
                                       group->common.control.targetId);
    if (!Mummy_TryRoute_defeat(motionFlags, 0x200, group->route, &actor->base.body.position,
                               &group->common.control.targetPosition)) {
        Callback_InvokeActor(actor, group->fallback);
        return 1;
    }
    SceneActorChase_SetActorFlags(actor, 16);
    actor->base.animationDurationScale = Div(64, 3);
    SceneActorChase_ClearActorFlags(actor, 0x800000);
    body->interactionFrames = 4;
    SceneActorChase_SetFlagComponent((void *)motionFlags, 0x200);
    {
        u32 mask = 0x1000000;
        actor->base.statusFlags |= mask;
    }
    SceneActorAttachment_RetargetNearestPlayer(actor, &group->common.control.targetPosition);
    if (started)
        return 1;
failed:
    return 0;
}

void Mummy_UpdateAttackCollider(struct ChaseActor *actor);

void Mummy_CountDownBombTimers(struct ChaseActor *actor);

void Mummy_CountDownStraightRouteCooldown(struct ChaseActor *actor);

void Mummy_UpdateBurnDamage(struct ChaseActor *actor);

void Mummy_UpdateInteractionTimer(struct ChaseActor *actor);

s32 Mummy_UpdateFrameTimers(void *p)
{
    Mummy_UpdateAttackCollider(p);
    Mummy_CountDownBombTimers(p);
    Mummy_CountDownStraightRouteCooldown(p);
    Mummy_UpdateBurnDamage(p);
    Mummy_UpdateInteractionTimer(p);
    return 1;
}

void Mummy_ClearRouteFlagsOutsidePlayerRoute(struct ChaseActor *actor);

s32 Mummy_UpdateAfterControl(void *actor)
{
    Mummy_ClearRouteFlagsOutsidePlayerRoute(actor);
    return 1;
}

void Mummy_SelectAttack(struct ChaseActor *actor);

void Mummy_ReactToFoundTarget(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeStateEntry(actor)) {
        SceneActorChase_SetControl(actor, Mummy_UpdateFindPause, 10);
        SceneActorChase_StartFindReaction(actor);
    } else if (actor->base.stepDone) {
        Mummy_SelectAttack(actor);
    } else {
        ++actor->base.stateTimer;
    }
}

void Mummy_WaitAfterLosingTarget(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    SceneActorControl_TakeStateEntry(actor);
    if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque))
        return;
    if (!((s32)actor->base.stateTimer <= 60)) {
        SceneActorAttachment_ReplaceResponseSlot(actor, 0, 2, actor->base.category);
        SceneActorChase_SetState(actor, 3, 1, 0);
        SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAfterDelay, 14);
        if ((SceneActorChase_ReadMotionFlags(actor)) & 0x80) {
            actor->base.behaviorFlags |= 0x80;
            if (!SceneActorChase_Arrive(actor)) {
                if (!SceneActorChase_TryRoute(actor, group->route, &actor->base.body.position,
                                              &actor->base.tracking.target->position)) {
                    Callback_InvokeActor(actor, group->fallback);
                    return;
                }
            }
            SceneActorChase_SetFlagComponent(&group->common.gate.flags, 4);
            SceneActorDelay_Prepare(&group->response, group->common.gate.control, 12, 30);
        } else {
            SceneActorChase_SetActorFlags(actor, 0x10);
            SceneActorDelay_Prepare(&group->response, actor->base.onAlternateEntry, 7, 30);
            SceneActorChase_SnapToRoute(group->destination, &group->homeRoute);
            if (!SceneActorChase_TryRoute(actor, group->route, &actor->base.body.position,
                                          group->destination)) {
                SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0);
                SceneActorChase_SetState(actor, 3, 0, 0);
            } else
                group->destination->pad = 1;
        }
        return;
    }
    actor->base.stateTimer++;
}

static void *sMummyAltBehaviorHandlers[] = {
    Mummy_ReactToFoundTarget,
    Mummy_WaitAfterLosingTarget,
};

void Mummy_SetAlertTable(struct ChaseActor *actor)
{
    actor->base.alertCallbacks = sMummyAltBehaviorHandlers;
}

// confidence=low: waits for a timer, then replaces response slot 0 and restarts the behavior.

void Mummy_WaitReplaceResponse(struct ChaseActor *actor)
{
    struct SceneActorRegistryControlGroup *group = &actor->group.common;
    if (Chase_TakeArrived(actor)) {
        DEBUG_PRINT();
    }
    if (!(u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque)) {
        if ((s32)actor->base.stateTimer >= group->gate.counter) {
            SceneActorAttachment_ReplaceResponseSlot(actor, 0, 2, actor->base.category);
            Chase_SetBehavior(actor, MUMMY_ACTION_ROUTE_ADVANCE);
        } else {
            actor->base.stateTimer++;
        }
    }
}

// Tentative: consumes route probes and selects navigation or a descriptor turn.

s32 NavMesh_ConsumeProbeEvent(void *);

u8 SceneActorBehavior_RequestDescriptorTurn(void *, void *, s32, s32, s32);

u8 SceneActorBehavior_AccelerateTowardDescriptor(void *, void *, s32, s32, s32);

u8 SceneActorRoute_TryRecoveryDetour(void *);

u8 Mummy_RequestStraightRoute(struct ChaseActor *actor);

struct MummyProbeGroup {
    struct SceneActorChaseGroup *group;
};

static inline struct MummyProbeGroup Mummy_ProbeGroup(void *object)
{
    struct ChaseActor *actor = object;
    struct MummyProbeGroup owner;
    owner.group = SceneActorChase_GroupOf(actor);
    return owner;
}

static inline void Mummy_BeginProbeTurn(void *object, u32 saved, const u16 *randomSamples)
{
    struct ChaseActor *actor = object;
    struct MummyProbeGroup owner = Mummy_ProbeGroup(object);
    struct SceneActorChaseGroup *group = owner.group;
    if (!SceneActorContact_MotionFlags(actor, 0x400) &&
        !SceneActorChase_TestField((u16 *)&actor->group.common.gate.flags, 4)) {
        group->turn.direction =
            SceneActorChase_RandomDirectionExcept(actor->base.body.direction, randomSamples);
        SceneActorChase_SaveControl(&group->response.saved, actor);
        group->turn.savedDirection = saved;
        SceneActorChase_SetControl(actor, group->turnControl, 0x1B);
        SceneActorChase_SetState(actor, 3, 1, 0);
        group->turn.turnsRemaining = 2;
    }
}

static inline void Mummy_SetBehavior(struct ChaseActor *actor, u32 behavior)
{
    actor->base.state = 0;
    actor->base.phase = 0;
    actor->base.behavior = behavior;
    SceneActorChase_ResetStateEntry(actor);
}

void Mummy_UpdateProbeNavigation(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    struct Mummy *body = actor->base.context;
    s32 speed;
    const u16 *randomSamples = gRandomTable;
    if (SceneActorControl_TakeStateEntry(actor)) {
        u16 *field = &body->flags;
        u32 mask = ~MUMMY_FLAG_FOLLOWING_AFTER_THROW;
        mask &= *field;
        *field = mask;
    }
    if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque))
        return;
    speed = Callback_InvokeActor(actor, actor->base.animationQuery.opaque);
    SceneActorTurn_ApplyActorDuration(actor);
    if (NavMesh_ConsumeProbeEvent(group->route)) {
        if (SceneActorBehavior_RequestDescriptorTurn(actor, group->route, 32, 32, speed)) {
            if (!SceneActorChase_TestField((u16 *)&group->common.gate.flags, 4)) {
                if (SceneActorRoute_TryRecoveryDetour(actor))
                    return;
                if (SceneActorChase_TestField((u16 *)&group->common.gate.flags, 1)) {
                    Mummy_BeginProbeTurn(actor, (((actor->base.nextDirection + 5) & 7) << 5),
                                         randomSamples);
                    return;
                }
            }
            Mummy_SetBehavior(actor, MUMMY_ACTION_ENTRY_TRANSITION);
        }
    } else if (SceneActorBehavior_AccelerateTowardDescriptor(actor, group->route, 32, 32, speed)) {
        if (SceneActorChase_Bits32(&gPlayers[0]->statusFlags, 8) && !body->straightRouteCooldown) {
            if (Mummy_RequestStraightRoute(actor))
                return;
        }
        Mummy_SetBehavior(actor, MUMMY_ACTION_RESUME_DELAYED_ROUTE);
        return;
    }
    actor->base.stateTimer++;
}

/* This class's own copies of the shared chase inlines it compiles differently. */

static inline u8 Mummy_Arrive_pursuit(void *obj)
{
    struct ContactPosition target;
    struct ChaseActor *actor = obj;
    struct SceneActorChaseGroup *group = SceneActorChase_GroupOf(obj);
    struct SceneActorChaseTracking *tracking = &actor->base.tracking;
    s32 cell, player;
    const u16 *randomSamples = gRandomTable;
    void **callback;
    Mummy_SnapToRoute(group->destination, &group->homeRoute);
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
        cell = SceneActorChase_CellIndex((t)->position.x >> 8, (t)->position.z >> 8);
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
        SceneActorChase_SetBehavior(actor, MUMMY_ACTION_PROBE_NAVIGATION);
    } else {
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        SceneActorChase_SetBehavior(actor, MUMMY_ACTION_CONTACT_RECOVERY);
        Mummy_SnapToRoute(group->destination, &group->homeRoute);
        (group->destination)->y =
            SceneActorChase_HeightAt(Mummy_CellAt(group->destination), group->destination);
        (group->destination)->pad = 0;
    }
    {
        u8 saved = actor->base.body.direction;
        Mummy_BeginTurn(obj, saved, randomSamples);
    }
    SceneActorTerrain_RequestRetreatRoute(obj);
    actor->base.animationDurationScale = 0x20;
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

void Mummy_ResumeDelayedRoute(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    struct Mummy *body = actor->base.context;
    if (SceneActorControl_TakeStateEntry(actor)) {
        SceneActorChase_SetControl(actor, actor->base.onStanding, 0);
        SceneActorChase_ClearMotionFlagComponent(actor, 0x200);
        SceneActorChase_ClearWordFlags(&actor->base.behaviorFlags, 0x80);
        group->common.control.timer = 0;
    }
    if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque))
        return;
    if ((s32)actor->base.stateTimer > 60) {
        SceneActorChase_ClearFlagComponent((void *)&group->common.gate.flags, 6);
        SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAfterDelay, 14);
        SceneActorDelay_Prepare(&group->response, group->common.gate.control, 12, 30);
        SceneActorChase_SetState(actor, 3, 1, 0);
        if (body->straightRouteCooldown &&
            actor->base.terrainCell ==
                ((struct SceneActorContactTarget *)actor->base.tracking.target)->cell->index) {
            if (Mummy_RequestStraightRoute(actor))
                return;
            Mummy_ChooseRoute(actor);
            SceneActorMovement_ResolveRoutePosition(actor);
            SceneActorChase_SetFlagComponent(&group->common.gate.flags, 4);
        } else
            Mummy_Arrive_pursuit(actor);
    } else
        actor->base.stateTimer++;
}

/* Action MUMMY_ACTION_FOLLOW_PLAYER_ROUTE: walk the route descriptor; at a turn go to
 * MUMMY_ACTION_TURN_ON_PLAYER_ROUTE, at its end to MUMMY_ACTION_STAND_ON_PLAYER_ROUTE. */

void Mummy_FollowPlayerRoute(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    s32 motion;
    SceneActorControl_TakeStateEntry(actor);
    if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque))
        return;
    motion = Callback_InvokeActor(actor, actor->base.animationQuery.opaque);
    SceneActorTurn_ApplyActorDuration(actor);
    if (!NavMesh_ConsumeProbeEvent(group->route)) {
        if (SceneActorBehavior_AccelerateTowardDescriptor(actor, group->route, 32, 32, motion)) {
            Chase_SetBehavior(actor, MUMMY_ACTION_STAND_ON_PLAYER_ROUTE);
            return;
        }
    } else {
        if (SceneActorBehavior_RequestDescriptorTurn(actor, group->route, 32, 32, motion))
            Chase_SetBehavior(actor, MUMMY_ACTION_TURN_ON_PLAYER_ROUTE);
    }
    actor->base.stateTimer++;
}

s32 Callback_InvokeActor(void *, void *);

void Mummy_UpdatePlayerRoute(struct ChaseActor *actor);

void Mummy_TurnOnPlayerRoute(struct ChaseActor *actor)
{
    u8 busy;
    if (SceneActorControl_TakeStateEntry(actor)) {
        void *control = actor->base.onEntry;
        SceneActorChase_SetControl(actor, control, 2);
    }
    busy = Callback_InvokeActor(actor, actor->base.contactQuery.opaque);
    if (!busy) {
        if (actor->base.stepDone) {
            SceneActorAnimation_SelectDirectionalEntry(&actor->base, MUMMY_ANIM_IDLE);
            SceneActorChase_SetBehavior(actor, MUMMY_ACTION_FOLLOW_PLAYER_ROUTE);
            SceneActorChase_SetControl(actor, Mummy_UpdatePlayerRoute, MUMMY_CONTROL_PLAYER_ROUTE);
        } else
            actor->base.stateTimer++;
    }
}

/* Mummy_StandOnPlayerRoute: SceneActorControl_UpdatePersistentPhase variant: control Mummy_UpdatePlayerRoute kind 39, no shadow toggle, update callback via Callback_InvokeActor (provisional name) */

void Mummy_StandOnPlayerRoute(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        SceneActorChase_SetControl(actor, Mummy_UpdatePlayerRoute, MUMMY_CONTROL_PLAYER_ROUTE);
    }
    if (!(u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque))
        ++actor->base.stateTimer;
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
void SceneActorControl_UpdateEntryTransition(struct ChaseActor *);
static void *sMummyActionHandlers[] = {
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
    Mummy_UpdateProbeNavigation,
    SceneActorControl_UpdateEntryTransition,
    Mummy_ResumeDelayedRoute,
    Mummy_WaitReplaceResponse,
    Mummy_FollowPlayerRoute,
    Mummy_TurnOnPlayerRoute,
    Mummy_StandOnPlayerRoute,
};

void Mummy_SetActionTable(struct ChaseActor *actor)
{
    actor->base.actionCallbacks = sMummyActionHandlers;
}

/* Throw one bouncing bomb per variant level (paletteOffset 0: one, 1: two, else three) toward the
 * target. The first bomb flies at the horizontal distance divided by a factor that grows with the
 * height difference (15 to 34 frames), at least 10 and at most maxBombSpeed; it is aimed at the
 * target when that lies within 28 of the facing quadrant, else straight ahead. Each further bomb
 * flies 1.4 times as fast with 4/5 of the previous fuse (BouncingBomb_Spawn takes the fuse as its
 * timer). */

s32 Div(s32, s32);

struct BouncingObject;
struct BouncingObject *BouncingBomb_Spawn(struct ContactPosition *source,
                                          struct ContactPosition *delta,
                                          struct ContactPosition *target, u32 shot, u32 category,
                                          u32 strength, u32 id);

extern s16 gSineTable[];

static inline s32 Scale(s32 value)
{
    if (value >= 0)
        return value >> 12;
    return -(-value >> 12);
}

static inline s32 Abs(s32 value)
{
    return value < 0 ? -value : value;
}

void Mummy_ThrowBombVolley(struct ChaseActor *actor)
{
    struct Mummy *body = actor->base.context;
    struct ContactPosition source = actor->base.body.position;
    struct ContactPosition delta;
    struct ContactPosition *velocity;
    s32 divisor, facing, difference;
    s32 heightDifference;
    s32 speed;
    s32 count, i;
    s32 direction;
    s32 strength;
    source.y += 200;
    heightDifference = source.y - actor->base.tracking.target->position.y;
    if (heightDifference <= 255)
        divisor = 15;
    else if (heightDifference <= 511)
        divisor = 20;
    else if (heightDifference <= 767)
        divisor = 23;
    else if (heightDifference <= 1023)
        divisor = 27;
    else
        divisor = 34;
    MovementCurve_SubtractPositions(&delta, &actor->base.body.position,
                                    &actor->base.tracking.target->position);
    {
        s32 x = delta.x, z;
        s32 ax = Abs(x), az;
        z = delta.z;
        if (ax > (Abs(z)))
            speed = Div(x, divisor);
        else
            speed = Div(z, divisor);
        speed = Abs(speed);
    }
    if (speed <= 10)
        speed = 10;
    if (speed > body->maxBombSpeed)
        speed = body->maxBombSpeed;
    switch (actor->base.paletteOffset) {
        case 0:
            count = 1;
            break;
        case 1:
            count = 2;
            break;
        default:
            count = 3;
            break;
    }
    facing = ((actor->base.body.direction + 32) & 255) >> 6 << 6;
    difference = actor->base.tracking.heading - facing;
    if (difference > 128)
        difference -= 256;
    else if (difference < -128)
        difference += 256;
    direction = difference;
    if (Abs(direction) > 28)
        direction = facing;
    else
        direction = actor->base.tracking.heading;
    i = count;
    strength = body->bombFuse;
    for (; i != 0; i--) {
        velocity = &delta;
        velocity->x = Scale(gSineTable[(direction + 64) & 255] * speed);
        velocity->y = 0;
        velocity->z = Scale(gSineTable[direction & 255] * speed);
        {
            u32 shot = actor->base.attacks.power[2];
            u32 category = actor->base.attacks.knockback[2];
            BouncingBomb_Spawn(&source, &delta, &actor->base.tracking.target->position, shot,
                               category, strength, actor->base.body.id);
        }
        strength = Div(strength << 3, 10);
        speed += Div(speed << 2, 10);
    }
    Sound_PlaySong(0x101);
}

void SceneActorControl_OnIdle(u8 *);

void Mummy_SelectAttack(struct ChaseActor *actor)
{
    struct Mummy *context = actor->base.context;
    if (actor->base.tracking.distance < context->leapDistance) {
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0x10);
        SceneActorChase_SelectState(actor, SCENE_ACTOR_STATE_ACTIVE, 2, 0);
        SceneActorChase_ResetStateEntry(actor);
    } else {
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0x10);
        SceneActorChase_SelectState(actor, SCENE_ACTOR_STATE_ACTIVE, 2, 1);
        SceneActorChase_ResetStateEntry(actor);
    }
}

/* This class's own copies of the shared chase inlines it compiles differently. */

static inline u8 Mummy_ArriveWithDirectFallback(void *obj)
{
    struct ContactPosition target;
    struct ChaseActor *actor = obj;
    struct SceneActorChaseGroup *group = SceneActorChase_GroupOf(obj);
    struct SceneActorChaseTracking *tracking = &actor->base.tracking;
    s32 cell, player;
    const u16 *randomSamples = gRandomTable;
    void **callback;
    SceneActorChase_SnapToRoute(group->destination, &group->homeRoute);
    if (SceneActorChase_Test(gEngineFlags, 0x4800)) {
        struct SceneActorChaseTarget *t = tracking->target;
        if (!t)
            goto invalid_target;
        player = SceneActorChase_PlayerSlot(t);
        if (player < 0) {
        invalid_target:
            Callback_InvokeActor(actor, group->fallback);
            return 0;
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
        SceneActorChase_SetBehavior(actor, MUMMY_ACTION_PROBE_NAVIGATION);
    } else {
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        SceneActorChase_SetBehavior(actor, MUMMY_ACTION_CONTACT_RECOVERY);
        SceneActorChase_SnapToRoute(group->destination, &group->homeRoute);
        (group->destination)->y = SceneActorChase_HeightAt(
            SceneActorChase_CellAt(group->destination), group->destination);
        (group->destination)->pad = 0;
    }
    {
        u8 saved = actor->base.body.direction;
        Mummy_BeginTurn(obj, saved, randomSamples);
    }
    SceneActorTerrain_RequestRetreatRoute(obj);
    actor->base.animationDurationScale = 0x20;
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

static inline u8 FindPath(struct ChaseActor *actor, s32 goal)
{
    s32 cell = actor->base.terrainCell;
    s32 y = actor->base.body.position.y;
    u32 kind = SceneActorTerrain_GetCell(cell)->shapeAndHeight >> 4;
    s32 total = SceneActorPath_Width() * SceneActorPath_Height();
    return SceneActorPath_CanReach(cell, goal, y, kind, total);
}

u8 Mummy_TryDirectPursuit(struct ChaseActor *actor)
{
    struct Mummy *body = actor->base.context;
    struct SceneActorChaseGroup *group = &actor->group;
    const struct SceneActorContactTarget *target = (const void *)actor->base.tracking.target;
    s32 goal = target->cell->index;
    if (group->common.control.targetId != gTrackedPlayerId[0])
        return 0;
    if (goal == actor->base.terrainCell)
        return 1;
    if (FindPath(actor, goal))
        return 1;
    if ((!body->straightRouteCooldown) && (actor->base.terrainCell == goal)) {
        Mummy_RequestStraightRoute(actor);
        return 0;
    }
    SceneActorChase_TrackPlayer(actor);
    Mummy_ArriveWithDirectFallback(actor);
    return 0;
}

/* Mummy_FaceAndCheckStraightPath: faces the actor toward its target and checks that the grid cells along the row/column from its cell to the goal cell are passable (SceneActorTerrain_CanTraverseCell); restores the facing on failure (provisional) */

u8 SceneActorTerrain_CanTraverseCell(s32, s32, s32, u32);

s32 Math_Atan2(s32, s32);

static inline u8 CanReach(s32 cell, s32 goal, s32 y, u32 kind, s32 total)
{
    s32 i, col;
    if (cell < goal) {
        i = cell + 1;
        for (col = Mod(i, SceneActorTerrain_Width());
             col < SceneActorTerrain_Width() && SceneActorTerrain_CanTraverseCell(cell, i, y, kind);
             i++, col++) {
            if (i == goal)
                return 1;
        }
        for (i = cell + SceneActorTerrain_Width();
             total > i && SceneActorTerrain_CanTraverseCell(cell, i, y, kind);
             i += SceneActorTerrain_Width()) {
            if (i == goal)
                return 1;
        }
    } else {
        i = cell - 1;
        for (col = Mod(i, SceneActorTerrain_Width());
             col >= 0 && SceneActorTerrain_CanTraverseCell(cell, i, y, kind); i--, col--) {
            if (i == goal)
                return 1;
        }
        for (i = cell - SceneActorTerrain_Width();
             i >= 0 && SceneActorTerrain_CanTraverseCell(cell, i, y, kind);
             i -= SceneActorTerrain_Width()) {
            if (i == goal)
                return 1;
        }
    }
    return 0;
}

static inline u8 FindPath_FaceAndCheckStraightPath(struct ChaseActor *actor, s32 goal)
{
    s32 cell = actor->base.terrainCell;
    s32 y = actor->base.body.position.y;
    u32 kind = SceneActorTerrain_GetCell(cell)->shapeAndHeight >> 4;
    s32 total = SceneActorTerrain_Width() * SceneActorTerrain_Height();
    return CanReach(cell, goal, y, kind, total);
}

u8 Mummy_FaceAndCheckStraightPath(struct ChaseActor *actor)
{
    struct SceneActorContactTarget *target = (void *)actor->base.tracking.target;
    s32 goal = target->cell->index;
    u8 saved = actor->base.body.direction;
    struct ContactPosition delta;

    Chase_Delta(&delta, &actor->base.body.position, &target->target.position);
    actor->base.body.direction = Math_Atan2(delta.x, delta.z);
    if (goal == actor->base.terrainCell)
        return TRUE;
    if (FindPath_FaceAndCheckStraightPath(actor, goal))
        return TRUE;
    actor->base.body.direction = saved;
    return FALSE;
}

bool32 Mummy_IsPlayerAgainstWall(void)
{
    struct Player *player = gPlayers[0];
    u32 mask = 8;
    if (player->statusFlags & mask)
        return TRUE;
    return FALSE;
}

/* Walk to the last open cell straight ahead (in the facing quadrant), unless the last such walk is
 * less than 240 frames old (straightRouteCooldown). */

u8 Mummy_RequestStraightRoute(struct ChaseActor *actor)
{
    struct Mummy *state = actor->base.context;
    struct SceneActorChaseGroup *nav = &actor->group;
    s32 dest;
    struct ContactPosition pos;

    if (state->straightRouteCooldown)
        return 0;
    dest = SceneActorTerrain_LastOpenCell(actor, (((actor->base.body.direction + 0x20) >> 6) & 3));
    if (dest == actor->base.terrainCell)
        return 0;
    SceneActorTerrain_GetCenter(dest, &pos);
    pos.y = actor->base.body.position.y;
    if (!SceneActorTerrain_RequestPath(actor, nav->route, &actor->base.body.position, &pos)) {
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0);
        SceneActorChase_SetState(actor, 3, 0, 0);
        return 0;
    }
    state->straightRouteCooldown = 0xF0;
    return 1;
}

s32 Mummy_IsAttackReady(struct ChaseActor *actor)
{
    struct Mummy *context = actor->base.context;
    if (actor->base.tracking.distance >= context->leapDistance && context->bombCooldown != 0)
        return 0;
    return 1;
}

void Mummy_ReactToTarget(struct ChaseActor *actor)
{
    struct Mummy *parent;
    SceneActorChase_ClearWordFlags(&actor->base.statusFlags, 4);
    parent = actor->base.context;
    SceneActorChase_ClearFlagComponent((void *)&parent->flags, MUMMY_FLAG_BUSY_ROUTE);
    if (SceneActorChase_TrackingFlags(&actor->base.tracking, 8)) {
        SceneActorChase_ArmGate(actor);
        if (SceneActorChase_MotionFlags(actor, 0x100))
            return;
        Mummy_SelectAttack(actor);
    } else {
        SceneActorChase_SetPhase(actor, 1, 0);
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0x10);
    }
    MonsterInit_SetTargetingFlags(&actor->base.tracking, 8);
}

void Mummy_OnMovementUpdate(struct ChaseActor *actor)
{
    if (!(SceneActorContact_MotionFlags(actor, 0x100)))
        Mummy_RequestStraightRoute(actor);
}

s32 Mummy_IsAttackReady(struct ChaseActor *actor);

u8 Mummy_TryDirectPursuit(struct ChaseActor *actor);

void SceneActorTarget_ResetContactResponse(void *);

static inline u8 Mummy_TestContext(struct Mummy *context, u32 mask)
{
    if (context->flags & mask)
        return 1;
    return 0;
}

static inline u8 Mummy_TestContextOwned(struct Mummy *context, u32 mask,
                                        struct SceneActorChaseFlags16 **field)
{
    struct SceneActorChaseFlags16 *flags = (void *)&context->flags;
    u32 value = flags->value;
    value &= mask;
    *field = flags;
    if (value)
        return 1;
    return 0;
}

static inline void Mummy_SetTrackingFlags(struct SceneActorChaseTracking *tracking, u8 bits)
{
    tracking->flags |= bits;
}

static inline u8 Mummy_Arrive_path(void *obj, struct SceneActorChaseTracking *tracking)
{
    struct ContactPosition target;
    struct ChaseActor *actor = obj;
    struct SceneActorChaseGroup *group = SceneActorChase_GroupOf(obj);
    s32 cell, player;
    const u16 *randomSamples = gRandomTable;
    void **callback;
    SceneActorChase_SnapToRoute(group->destination, &group->homeRoute);
    if (SceneActorChase_Test(gEngineFlags, 0x4800)) {
        struct SceneActorChaseTarget *t = tracking->target;
        if (!t)
            goto invalid_target;
        player = SceneActorChase_PlayerSlot(t);
        if (player < 0) {
        invalid_target:
            Callback_InvokeActor(actor, group->fallback);
            return 0;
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
        Mummy_SetBehavior(actor, MUMMY_ACTION_PROBE_NAVIGATION);
    } else {
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        Mummy_SetBehavior(actor, MUMMY_ACTION_CONTACT_RECOVERY);
        SceneActorChase_SnapToRoute(group->destination, &group->homeRoute);
        (group->destination)->y = SceneActorChase_HeightAt(
            SceneActorChase_CellAt(group->destination), group->destination);
        (group->destination)->pad = 0;
    }
    {
        u8 saved = actor->base.body.direction;
        SceneActorChase_BeginTurn(obj, saved, randomSamples);
    }
    SceneActorTerrain_RequestRetreatRoute(obj);
    actor->base.animationDurationScale = 0x20;
    return 0;
reroute:
    SceneActorChase_CellCenter(cell, &target);
    if (SceneActorChase_TryRoute(obj, group->route, &actor->base.body.position, &target))
        return 1;
    callback = &group->fallback;
    Callback_InvokeActor(actor, *callback);
    return 0;
}

static inline struct SceneActorChaseTarget **
Mummy_BeginContactTracking(struct SceneActorChaseTracking *tracking, u8 bits)
{
    tracking->flags |= bits;
    return &tracking->target;
}

u8 Mummy_TryEngageTarget(struct ChaseActor *actor)
{
    struct Mummy *context = actor->base.context;
    struct SceneActorChaseGroup *group = &actor->group;
    struct SceneActorChaseTarget **target;
    struct SceneActorContactNode *contact;
    u16 cell;
    struct SceneActorChaseFlags16 *contextFlags;
    s32 x;
    s32 z;
    if (SceneActorContact_MotionFlags(actor, 0x10))
        return 0;
    if ((u8)Callback_InvokeActor(actor, actor->base.targetQuery))
        return 1;
    if (SceneActorContact_MotionFlags(actor, 0x100))
        return 0;
    if (!SceneActorContact_MotionFlags(actor, 0x200))
        return 0;
    if (!SceneActorChase_StatusFlags(actor, 0x1000000))
        return 0;
    if (group->common.control.targetId != gTrackedPlayerId[0])
        return 0;
    target = Mummy_BeginContactTracking(&actor->base.tracking, 2);
    if (!actor->base.tracking.limit)
        goto restore;
    contact = SceneActorContacts_SelectForActor(actor, 2);
    if (!contact)
        goto restore;
    (*target) = contact->object;
    cell = ((struct SceneActorContactTarget *)(*target))->cell->index;
    if (*(u32 *)actor->base.unknown100) {
        if (SceneActorChase_TestField(&actor->base.placementFlags, 2))
            (*target) = &((struct SceneActorChasePlayer *)gPlayers[0])->target;
        else if (!(*target))
            goto threshold;
        x = (*target)->position.x - actor->base.body.position.x;
        z = (*target)->position.z - actor->base.body.position.z;
        actor->base.tracking.heading = Math_Atan2(x, z);
        actor->base.tracking.distance = (x * x) + (z * z);
    threshold:
        if (!((u8)Mummy_IsAttackReady(actor))) {
            if (Mummy_TestContext(context, MUMMY_FLAG_BUSY_ROUTE))
                return 0;
            Mummy_Arrive_path(actor, (void *)target);
            return 0;
        }

        if (!Mummy_TryDirectPursuit(actor))
            return 0;
        if (SceneActorChase_TrackingFlags((void *)target, 8)) {
            if (actor->base.savedTargetCell != cell) {
                SceneActorChase_TryRoute(actor, group->route, &actor->base.body.position,
                                         &(*target)->position);
                actor->base.savedTargetCell = cell;
            }
        } else
            SceneActorTarget_ResetContactResponse(actor);
        SceneActorChase_SetReactionFlags(actor, 0x80);
        Mummy_SetTrackingFlags((void *)target, 0x10);
        return 1;
    }
    if (SceneActorTurn_ActorFlags(actor, 0x80) && (!SceneActorContact_MotionFlags(actor, 0x400)))
        goto restore;
    if (Mummy_TestContext(context, MUMMY_FLAG_BUSY_ROUTE))
        goto restore;
    if (actor->base.animationDurationScale != 64)
        return 0;
    if (group->common.control.targetId != gTrackedPlayerId[0])
        return 0;
    SceneActorChase_SetReactionFlags(actor, 0x100);
restore:
    if (Mummy_TestContextOwned(context, MUMMY_FLAG_INVESTIGATING, &contextFlags)) {
        SceneActorAttachment_ReplaceResponseSlot(actor, 0, 1, actor->base.category);
        SceneActorChase_ClearFlagComponent(contextFlags, MUMMY_FLAG_INVESTIGATING);
    }

    return 0;
}

void SceneActorCollision_InitBody(struct ChaseActor *, void *, void *, void *, void *);

void SceneActorCollision_InitAttack(struct ChaseActor *, void *, void *, void *, u32, void *);

void Mummy_OnBodyCollision(void *, void *, void *);

void Mummy_OnAttackCollision(u8 *, struct ContactCollider *, u8 *);

void Mummy_InitCollision(struct ChaseActor *actor)
{
    struct ContactPosition bodySize, bodyOffset, attackSize, attackOffset;
    bodySize.x = 0x20;
    bodySize.y = 0x80;
    bodySize.z = 0x20;
    bodyOffset.x = 0;
    bodyOffset.y = 0x80;
    bodyOffset.z = 0;
    SceneActorCollision_InitBody(actor, &bodySize, &bodyOffset, Mummy_OnBodyCollision, actor);
    attackSize.x = 0x20;
    attackSize.y = 0x64;
    attackSize.z = 0x20;
    attackOffset.x = 0;
    attackOffset.y = 0x80;
    attackOffset.z = 0;
    SceneActorCollision_InitAttack(actor, &attackSize, &attackOffset, Mummy_OnAttackCollision, 0,
                                   actor);
}

s32 SceneActorProfiles_FindOrAdd(u32, u32);

void Mummy_InitProfile(struct ChaseActor *actor)
{
    actor->base.profileId = SceneActorProfiles_FindOrAdd(1, 0);
}

// confidence=low: selects attack bounds and properties from mummy movement flags.

void Collider_SetAttackProperties(struct ContactCollider *, u32, u32, u32, u32, u32);

struct BoundsBits {
    u32 x : 16;
    u32 y : 16;
    u32 z : 16;
    u32 pad : 16;
};

static inline void ApplyAttack(struct ChaseActor *actor, struct ContactCollider *collider,
                               u32 alternate, u32 mask)
{

    u32 damage;
    u32 element;
    u32 response;
    u32 flags;
    if (alternate) {
        damage = actor->base.attacks.power[1];
        element = actor->base.attacks.knockback[1];
        flags = actor->base.attacks.attributes[1];
        {
            u32 extra = mask;
            flags |= extra;
        }
        response = actor->base.attacks.invincibilityFrames[1];
    } else {
        damage = actor->base.attacks.power[0];
        element = actor->base.attacks.knockback[0];
        flags = actor->base.attacks.attributes[0];
        response = actor->base.attacks.invincibilityFrames[0];
    }
    Collider_SetAttackProperties(collider, damage, element, 0, flags, response);
}

void Mummy_UpdateAttackCollider(struct ChaseActor *actor)
{
    struct BoundsBits bounds;

    if (SceneActor_ActionsBlocked(actor))
        return;
    if (actor->base.colliderA.responseValue)
        return;
    {
        u32 mask = 0x8000;
        if (mask & actor->base.motionFlags)
            return;
    }
    if (actor->base.motionFlags & 16) {
        struct ContactCollider *collider;

        bounds.x = 64;
        bounds.y = 100;
        bounds.z = 64;
        collider = &actor->base.colliderB;
        collider->bounds = *(struct ContactPosition *)&bounds;
        collider->contactFlags = 32;
        collider->flags = 0x2201;
        ApplyAttack(actor, collider, 1, 0x200004);
        SceneActorChase_SetReactionFlags(actor, 0x4000);
    } else if (actor->base.motionFlags & 0x100) {
        struct ContactCollider *collider;
        bounds.x = 32;
        bounds.y = 100;
        bounds.z = 32;
        collider = &actor->base.colliderB;
        collider->bounds = *(struct ContactPosition *)&bounds;
        collider->contactFlags = 16;
        collider->flags = 0x2201;
        ApplyAttack(actor, collider, 1, 0x20000);
    } else {
        struct ContactCollider *collider;
        bounds.x = 32;
        bounds.y = 100;
        bounds.z = 32;
        collider = &actor->base.colliderB;
        collider->bounds = *(struct ContactPosition *)&bounds;
        collider->contactFlags = 16;
        collider->flags = 0x2201;
        ApplyAttack(actor, collider, 0, 0);
    }
}

void Mummy_CountDownBombTimers(struct ChaseActor *actor)
{
    struct Mummy *context = actor->base.context;
    u32 mask = 0x40;
    if (!(actor->base.motionFlags & mask)) {
        if (context->bombCooldown != 0)
            --context->bombCooldown;
        if (context->bombWait != 0)
            --context->bombWait;
    }
}

void Sound_PlaySong(u32);

void SceneHud_SetTimedState(u32, s32, s32, s32, s32, s32);

void DamageNumberDisplay_Show(void *, s32, u32, void *, void *, u32);

/* The timed damage is provisionally called burn. The initial hit in
 * SceneActorReaction_ApplyEscalatingHit adds one visual effect per slot,
 * then starts a 600-frame damage timer. EffectGroup_Spawn increments
 * activeParts. Each additional part doubles the damage. */
static inline struct ContactCollider *Mummy_PrepareBurnContact(struct ChaseActor *actor,
                                                               u8 activeParts)
{
    struct ContactCollider *body = &actor->base.colliderA;

    body->cost = 1u << activeParts;
    return body;
}

static inline void Mummy_ShowBurnDamage(struct ChaseActor *actor)
{
    if (SceneActorDamage_ShouldShow(actor)) {
        struct ContactPosition offset;
        s32 health = actor->base.health;
        u32 max = (u16)actor->base.defaultHealth;
        s32 type = (s16)actor->base.hudKind;
        s32 param = (s16)actor->base.hudLabel;

        SceneHud_SetTimedState(actor->base.body.id, health, max, type, 0, param);
        ZeroFill8(&offset);
        if (actor->base.reactionSoundVariant || !(actor->base.hitAttributes & 0x20000))
            DamageNumberDisplay_Show(&actor->base.colliderA, actor->base.reactionSoundVariant, 0,
                                     &actor->base.body.position, &offset, 1);
    }
}

static inline void Mummy_ApplyBurnHit(struct ChaseActor *actor, const struct ContactCollider *body)
{
    u32 damage = body->cost;

    actor->base.health -= damage;
    if (!(actor->base.hitAttributes & 0x20000)) {
        SceneActorDamage_Flash(actor);
        SceneActorChase_SetActorFlags(actor, 0x8000);
        Mummy_ShowBurnDamage(actor);
    }
}

void Mummy_UpdateBurnDamage(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    s32 i;

    if (SceneActor_ActionsBlocked(actor))
        return;
    if (!group->burnTimer)
        return;
    if (actor->base.controlKind == 0x15) {
        u32 duration = 0x20;
        actor->base.paletteTimer = duration;
        HalfwordFlags_Clear(&actor->base.motionFlags, 0x10);
        actor->base.animationDurationScale = 0x40;
        SceneActorAttachment_ReplaceResponseSlot(actor, 0, 127, 0);
        SceneActorAttachment_ReplaceResponseSlot(actor, 1, 127, 0);
        SceneActorAttachment_ReplaceResponseSlot(actor, 3, 127, 0);
        SceneActorEffects_AdvanceSteps(actor, 4);
        group->burnTimer = 0;
        return;
    }
    if (group->effectConfig.activeParts > 2) {
        if (Mod(group->burnTimer, 16) == 0) {
            Sound_PlaySong(0x121);
            HalfwordFlags_Set(0x10, &actor->base.reactionFlags);
        }
    } else {
        if (Mod(group->burnTimer, 48) == 0) {
            Sound_PlaySong(0x121);
            HalfwordFlags_Set(0x20, &actor->base.reactionFlags);
        }
    }

    /* A slot that expires is cleared before its final decrement wraps. */
    if (group->burnCount) {
        for (i = 0; i < group->burnCount; i++) {
            u32 value = group->burnDurations[i];
            if (!value) {
                SceneActorEffects_AdvanceSteps(actor, 1);
                group->burnDurations[i] = value;
                group->activeBurnSlots &= ~(1 << i);
                group->burnCount--;
            }
            group->burnDurations[i]--;
        }
    }

    group->burnTimer--;
    if (Mod(group->burnTimer, 40) == 0) {
        struct ContactCollider *body =
            Mummy_PrepareBurnContact(actor, group->effectConfig.activeParts);
        actor->base.reactionSoundVariant = body->cost;
        Mummy_ApplyBurnHit(actor, body);
    }

    if (actor->base.health > 0)
        return;
    SceneActorTerrain_EnterState(actor, 3, 0, 0);
    SceneActorChase_SetControl(actor, actor->base.onDefeat, 17);
    SceneActor_AwardDefeat(actor);
    group->burnTimer = 0;
    actor->base.hitLockTimer = 0;
}

static u16 sMummyAnimationStepOffsets[] = {0x0, 0x78, 0x104, 0xC8};

s32 Mummy_GetAnimationStepOffset(struct ChaseActor *actor)
{
    struct SceneActorAnimationSequenceDrawable *drawable = actor->base.drawable;
    struct DisplaySequenceState *sequence = &drawable->sequence;
    if (sequence->elapsed == 0) {
        s32 step = Mod(sequence->index, 4);
        u32 mask = 0x10000;
        actor->base.statusFlags |= mask;
        if (step) {
            u16 durationScale = actor->base.animationDurationScale;
            s32 scale = 1;
            if (durationScale <= 0x1f)
                scale = 2;
            return sMummyAnimationStepOffsets[step] * scale;
        }
    }
    return 0;
}

void Mummy_CountDownStraightRouteCooldown(struct ChaseActor *actor)
{
    struct Mummy *context = actor->base.context;
    u32 mask = 0x40;
    if (!(actor->base.motionFlags & mask)) {
        if (context->straightRouteCooldown)
            context->straightRouteCooldown--;
    }
}

/* The neighbor cell in direction 0-3 (+x, +z, -x, -z) when it is open, else the Mummy's own. */

static inline s32 SceneActor_NextRowCell(const u16 *cell)
{
    s32 width = SceneActorTerrain_Width();
    return *cell + width;
}

static inline s32 SceneActor_PreviousRowCell(s32 cell)
{
    return cell - SceneActorTerrain_Width();
}

s32 Mummy_FindOpenNeighborCell(struct ChaseActor *actor, s32 direction)
{
    s32 result = actor->base.terrainCell;
    switch (direction) {
        case 0:
            if (SceneActor_IsAdjacentCellOpen(actor, result + 1))
                result = actor->base.terrainCell + 1;
            break;

        case 1:
            if (SceneActor_IsAdjacentCellOpen(actor, result + SceneActorTerrain_Width()))
                result = SceneActor_NextRowCell(&actor->base.terrainCell);
            break;

        case 2:
            if (SceneActor_IsAdjacentCellOpen(actor, result - 1))
                result = actor->base.terrainCell - 1;
            break;

        case 3:
            if (SceneActor_IsAdjacentCellOpen(actor, result - SceneActorTerrain_Width()))
                result = SceneActor_PreviousRowCell(actor->base.terrainCell);
            break;
    }

    return result;
}

s32 Nav_IsPositionInMesh(void *, struct ContactPosition *, struct ContactPosition *);

s32 Terrain_ApplyBlocked(void *, struct ContactPosition *, struct ContactPosition *);

s32 Mummy_FindOpenNeighborCell(struct ChaseActor *actor, s32 direction);

s32 Mummy_StepAwayFromBomb(struct Mummy *actor)
{
    struct ContactPosition target;
    struct Mummy *parent = actor->chase.base.context;
    struct SceneActorChaseGroup *group = &actor->chase.group;
    s32 direction = (((actor->chase.base.body.direction + 0x20) >> 6) + 2) & 3;
    s32 cell = 0;
    s32 count = 0;
    void *route;
    s32 result;
    for (; count <= 3; count++) {
        cell = Mummy_FindOpenNeighborCell(&actor->chase, direction);
        direction = (direction + 1) & 3;
        if (cell != actor->chase.base.terrainCell)
            break;
    }
    SceneActorTerrain_GetCenter(cell, &target);
    target.y = actor->chase.base.body.position.y;
    route = group->route;
    if (!(Nav_IsPositionInMesh(route, &actor->chase.base.body.position, &target))) {
        u16 *flags = &actor->chase.base.motionFlags;
        u32 mask = 0xFFFFFDFF;
        mask &= *flags;
        *flags = mask;
    } else {
        result = Terrain_ApplyBlocked(route, &actor->chase.base.body.position, &target);
        if (result) {
            if (result != 2)
                Memory_Clear(&actor->chase.base.body.motion, 8);
        } else {
            u16 *flags = &actor->chase.base.motionFlags;
            u32 mask = 0xFFFFFDFF;
            mask &= *flags;
            *flags = mask;
        }
    }
    parent->bombDodgeCooldown = 30;
    return 1;
}

/* Mummy_StepAwayFromBomb walks to the first open neighbor cell, starting with the one behind the
 * Mummy; Mummy_TryDodgeBomb starts that walk when a bouncing bomb lies near
 * (BouncingBomb_GetNearbyHeading), at most every 30 frames (bombDodgeCooldown). */

s32 BouncingBomb_GetNearbyHeading(const struct ContactPosition *);

s32 Mummy_StepAwayFromBomb(struct Mummy *actor);

u8 Mummy_TryDodgeBomb(struct ChaseActor *actor)
{
    struct Mummy *context = actor->base.context;
    struct Mummy *control;
    u32 mask;
    u16 *flags;
    if (context->bombDodgeCooldown) {
        context->bombDodgeCooldown--;
        return 0;
    }
    if (BouncingBomb_GetNearbyHeading(&actor->base.body.position) < 0) {
        struct Mummy *control = actor->base.context;
        u16 *flags = &control->flags;
        u32 mask = ~MUMMY_FLAG_DODGING_BOMB;
        *flags &= mask;
        context->bombDodgeCooldown = 0;
        return 0;
    }
    control = actor->base.context;
    mask = MUMMY_FLAG_DODGING_BOMB;
    flags = &control->flags;
    *flags = mask | *flags;
    Mummy_StepAwayFromBomb(actor);
    return 1;
}

static inline u8 IsPlayerTracked(struct ChaseActor *actor)
{
    u32 mask = 2;
    if (actor->base.placementFlags & mask)
        return 1;
    return 0;
}

u8 Mummy_TryTargetPlayerOnWall(struct ChaseActor *actor, struct ContactPosition *input,
                                   u32 playerId)
{
    struct SceneActorChaseGroup *group = &actor->group;
    struct ContactPosition delta;
    if (playerId != gTrackedPlayerId[0]) {
        return 0;
    }
    {
        struct Player *player = gPlayers[0];
        u32 mask = 8;
        if (!(player->statusFlags & mask)) {
            return 0;
        }
    }
    Vanargand_Difference(&delta, input, &actor->base.body.position);
    if ((delta.x * delta.x + delta.z * delta.z) >= group->common.control.radiusSquared) {
        return 0;
    }
    if (!(u8)Mummy_FaceAndCheckStraightPath(actor))
        goto fail;
    SceneActorChase_ClearActorFlags(actor, 0x80);
    {
        struct Mummy *parent = actor->base.context;
        u32 mask = MUMMY_FLAG_ENGAGED_WALL_PLAYER;
        mask |= parent->flags;
        parent->flags = mask;
    }
    actor->base.tracking.target = &((struct SceneActorChasePlayer *)gPlayers[0])->target;
    if (IsPlayerTracked(actor))
        actor->base.tracking.target = &((struct SceneActorChasePlayer *)gPlayers[0])->target;
    else if (!actor->base.tracking.target)
        goto ready;
    {
        s32 dx = actor->base.tracking.target->position.x - actor->base.body.position.x;
        s32 dz = actor->base.tracking.target->position.z - actor->base.body.position.z;
        actor->base.tracking.heading = Math_Atan2(dx, dz);
        actor->base.tracking.distance = dx * dx + dz * dz;
    }
ready: {
    u32 mask = 0x80;
    mask |= actor->base.reactionFlags;
    actor->base.reactionFlags = mask;
}
    return 1;
fail:
    return 0;
}

#define gSceneGridMap gTerrainMap

#define gSceneGridWidth gTerrainWidth

#define gSceneGridHeight gTerrainHeight

void SceneGrid_SnapPositionToCellCenter(struct ContactPosition *position, u32 cell)
{
    s32 x = position->x >> 8;
    s32 z = position->z >> 8;
    s32 index;
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        index = 0;
    else
        index = gTerrainMap->rows[z] + x;
    SceneActorTerrain_GetCenter(index, position);
}

void Memory_Clear(void *dst, s32 bytes); /* zero fill (bytes, then CpuSet words) */

void Mummy_ResetMotionState(struct ChaseActor *actor)
{
    SceneActorEffects_AdvanceSteps(actor, 4);
    Memory_Clear(actor->group.burnDurations, sizeof(actor->group.burnDurations));
    actor->group.activeBurnSlots = 0;
    actor->group.burnCount = 0;
}

// confidence=low: clears movement response flags and restores the response speed and sentinel.

static inline void ClearHalf(u16 *p, u32 mask)
{
    *p = *p & mask;
}

void Mummy_ResetResponseState(struct ChaseActor *actor)
{
    struct SceneActorChaseTracking *body = &actor->base.tracking;
    u32 mask = ~0x18;
    struct SceneActorRegistryControl *response;
    body->flags &= mask;
    SceneActorChase_ClearWordFlags(&actor->base.statusFlags, ROOM_ACTOR_STATUS_INTERACTING);
    actor->base.animationDurationScale = 64;
    actor->group.common.gate.flags = 0;
    actor->group.common.gate.counter = 0;
    ClearHalf(&actor->base.motionFlags, 0xFFFFFC7F);
    body->flags &= mask;
    response = &actor->group.common.control;
    if (SceneActorTurn_ActorFlags(actor, 0x200000)) {
        actor->base.statusFlags &= ~ROOM_ACTOR_STATUS_INTERACTING;
        ClearHalf(&actor->base.motionFlags, 0xFFFFFDFF);
        response->mode = 0;
        response->targetId = 0;
        response->timer = 0;
    }
    ClearHalf(&actor->base.motionFlags, 0xFFFFFBFF);
    actor->group.turn.turnsRemaining = -1;
}

// confidence=low: clears mummy motion counters and restarts the directional animation.

void Mummy_ResetMotionState(struct ChaseActor *actor);

void Mummy_ResetRevivalMotion(struct ChaseActor *actor)
{
    struct Mummy *body = actor->base.context;
    body->bombCooldown = 0;
    body->straightRouteCooldown = 0;
    body->bombDodgeCooldown = 0;
    body->bombWait = 0;
    body->flags = 0;
    actor->group.burnTimer = 0;
    body->counter6EE = 0;
    Mummy_ResetMotionState(actor);
    SceneActorAnimation_SelectDirectionalEntry(&actor->base, MUMMY_ANIM_IDLE);
    SceneActorMovement_ResolveRoutePosition(actor);
    {
        struct SceneActorControlMotionDrawable *drawable = actor->base.drawable;
        DisplaySequence_StepState(drawable, &drawable->sequence);
    }
}

void Mummy_OnClearActivityFlag(struct ChaseActor *actor)
{
    u32 *flags = &actor->base.statusFlags;
    u32 mask = ~2;
    *flags = *flags & mask;
}

void Mummy_UpdateInteractionTimer(struct ChaseActor *actor)
{
    struct Mummy *context = actor->base.context;
    if (context->interactionFrames)
        --context->interactionFrames;
    else {
        u32 *flags = &actor->base.statusFlags;
        u32 mask = 0xFEFFFFFF;
        *flags = *flags & mask;
    }
}

#define SceneEffect_CreateParticle ExplosionEffect_CreateDelayed

static u8 sMummyEffectPatternArguments[] = {0, 4, 8, 8};
static u16 sMummyEffectFourOffsetsX[] = {0xFF9A, 0x66, 0, 0};
static u16 sMummyEffectFourOffsetsZ[] = {0, 0, 0x66, 0xFF9A};
static u16 sMummyEffectTwoOffsetsX[] = {0xFFD0, 0x30};
static u16 sMummyEffectTwoOffsetsZ[] = {0, 0};

u8 *ExplosionEffect_CreateDelayed(void *, u32, s32, s32, s32, u32);

void Mummy_SpawnDefeatExplosions(struct ChaseActor *emitter)
{
    struct ContactPosition position;
    s32 i;
    position = emitter->base.body.position;
    position.y += 0x40;
    switch (emitter->base.paletteOffset) {
        case 0:
            ExplosionEffect_CreateDelayed(&position, 0, emitter->base.attacks.power[2],
                                          emitter->base.attacks.knockback[2], 0, 0);
            break;
        case 1:
            for (i = 0; i < 2; i++) {
                position = emitter->base.body.position;
                position.y += 0x40;
                position.x += sMummyEffectTwoOffsetsX[i];
                position.z += sMummyEffectTwoOffsetsZ[i];
                ExplosionEffect_CreateDelayed(&position, 0, emitter->base.attacks.power[2],
                                              emitter->base.attacks.knockback[2], 0,
                                              sMummyEffectPatternArguments[i]);
            }
            break;
        case 2:
            for (i = 0; i < 4; i++) {
                position = emitter->base.body.position;
                position.y += 0x40;
                position.x += sMummyEffectFourOffsetsX[i];
                position.z += sMummyEffectFourOffsetsZ[i];
                ExplosionEffect_CreateDelayed(&position, 0, emitter->base.attacks.power[2],
                                              emitter->base.attacks.knockback[2], 0,
                                              sMummyEffectPatternArguments[i]);
            }
            break;
    }
}

void Mummy_ClearRouteFlagsOutsidePlayerRoute(struct ChaseActor *actor)
{
    if (actor->base.controlKind != MUMMY_CONTROL_PLAYER_ROUTE) {
        struct Mummy *context = actor->base.context;
        u16 *flags = &context->flags;
        u32 mask = ~MUMMY_FLAG_BUSY_ROUTE;
        *flags = *flags & mask;
    }
}

/* This class's own copies of the shared chase inlines it compiles differently. */

static inline struct SceneActorChaseGroup *Mummy_GroupOf(struct ChaseActor *actor)
{
    return &actor->group;
}

static inline void Mummy_CellCenter(s32 cell, struct ContactPosition *position)
{
    s32 x = Mod(cell, Mummy_MapWidth(SceneActorChase_CurrentMap()));
    s32 z = Div(cell, Mummy_MapWidth(SceneActorChase_CurrentMap()));
    position->x = SceneActorChase_CellCenterCoordinate(x);
    {
        u32 attributes = SceneActorChase_CellProperties(cell)->attributes;
        u32 height = 15;
        height &= attributes;
        position->y = SceneActorChase_TerrainLevelHeight(height);
    }
    position->z = SceneActorChase_CellCenterCoordinate(z);
}

static inline void Mummy_BeginTurn_path(void *obj, u32 saved, const u16 *randomSamples)
{
    struct ChaseActor *actor = obj;
    struct SceneActorChaseGroup *group = Mummy_GroupOf(obj);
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

static inline u8 Mummy_Arrive_SelectMovementResponse(void *obj)
{
    struct ContactPosition target;
    struct ChaseActor *actor = obj;
    struct SceneActorChaseGroup *group = Mummy_GroupOf(obj);
    struct SceneActorChaseTracking *tracking = &actor->base.tracking;
    s32 cell, player;
    const u16 *randomSamples = gRandomTable;
    void **callback;
    SceneActorChase_SnapToRoute(group->destination, &group->homeRoute);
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
        cell = SceneActorChase_CellAt(&(t)->position);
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
        SceneActorChase_SetBehavior(actor, MUMMY_ACTION_PROBE_NAVIGATION);
    } else {
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        SceneActorChase_SetBehavior(actor, MUMMY_ACTION_CONTACT_RECOVERY);
        SceneActorChase_SnapToRoute(group->destination, &group->homeRoute);
        (group->destination)->y = SceneActorChase_HeightAt(
            SceneActorChase_CellAt(group->destination), group->destination);
        (group->destination)->pad = 0;
    }
    {
        u8 saved = actor->base.body.direction;
        Mummy_BeginTurn_path(obj, saved, randomSamples);
    }
    SceneActorTerrain_RequestRetreatRoute(obj);
    actor->base.animationDurationScale = 0x20;
    return 0;
reroute: {
    Mummy_CellCenter(cell, &target);
    if (Mummy_TryRoute(obj, group->route, &actor->base.body.position, &target))
        goto success;
}
    callback = &group->fallback;
invoke:
    Callback_InvokeActor(actor, *callback);
    return 0;
success:
    return 1;
}

/* Choose a route, react to contact, or resume pursuit in motion-flag priority order. */

u8 Mummy_SelectMovementResponse(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    if (!actor->base.reactionSoundVariant)
        Sound_PlaySong(0x211);
    else
        Sound_PlaySong(0xFD);
    SceneActorChase_ClearWordFlags(&actor->base.statusFlags, 4);
    if (SceneActorChase_QueryMotionFlags(actor, 0x10)) {
        SceneActorChase_ChooseRoute(actor);
        SceneActorMovement_ResolveRoutePosition(actor);
        SceneActorChase_SetBehavior(actor, MUMMY_ACTION_ROUTE_APPROACH);
        SceneActorChase_SetControl(actor, group->routeChoiceControl, 0x13);
        SceneActorChase_ClearMotionFlags(actor, 0x20);
        return 1;
    }
    if (SceneActorChase_QueryMotionFlags(actor, 0x2000)) {
        actor->base.body.direction = actor->base.reactionDirection + 0x80;
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, MUMMY_ANIM_IDLE);
        SceneActorChase_ClearMotionFlags(actor, 0x2020);
        SceneActorChase_SetActorFlags(actor, 0x10);
        group->destination->pad = 0;
        SceneActorChase_TrackPlayer(actor);
        if (!Mummy_Arrive_SelectMovementResponse(actor) &&
            !Mummy_TryRoute(actor, group->route, &actor->base.body.position,
                            &actor->base.tracking.target->position)) {
            Callback_InvokeActor(actor, group->fallback);
            return 0;
        }
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        SceneActorChase_SetBehavior(actor, MUMMY_ACTION_ROUTE_COMPLETION);
        actor->base.animationDurationScale = Div(64, 3);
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
    if (SceneActorChase_QueryMotionFlags(actor, 0x80)) {
        SceneActorChase_BeginContactAnimation(actor);
        if (!actor->base.tracking.target)
            return 0;
        SceneActorChase_SetActorFlags(actor, 0x80);
        SceneActorChase_GroupSetFlags(group, 4);
        SceneActorChase_TrackPlayer(actor);
        if (!Mummy_Arrive_SelectMovementResponse(actor)) {
            if (!Mummy_TryRoute(actor, group->route, &actor->base.body.position,
                                &actor->base.tracking.target->position)) {
                Callback_InvokeActor(actor, group->fallback);
                return 0;
            }
        }
        SceneActorChase_SetControl(actor, group->common.gate.control, 0x1A);
        SceneActorChase_SetBehavior(actor, MUMMY_ACTION_PROBE_NAVIGATION);
        return 1;
    } else {
        SceneActorChase_BeginContactAnimation(actor);
        if (!actor->base.tracking.target)
            return 0;
        SceneActorChase_SetActorFlags(actor, 0x10);
        group->destination->pad = 0;
        SceneActorChase_TrackPlayer(actor);
        if (!Mummy_Arrive_SelectMovementResponse(actor) &&
            !Mummy_TryRoute(actor, group->route, &actor->base.body.position,
                            &actor->base.tracking.target->position)) {
            Callback_InvokeActor(actor, group->fallback);
            return 0;
        }
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        SceneActorChase_SetBehavior(actor, MUMMY_ACTION_ROUTE_COMPLETION);
        actor->base.animationDurationScale = Div(64, 3);
        return 1;
    }
}

/* This class's own copies of the shared chase inlines it compiles differently. */

static inline void Mummy_BeginTurn_ResumePlayerPursuit(void *obj, u32 saved,
                                                       const u16 *randomSamples)
{
    struct ChaseActor *actor = obj;
    struct SceneActorChaseGroup *group = SceneActorChase_GroupOf(obj);
    if (!SceneActorChase_MotionFlags(actor, 0x400) &&
        !SceneActorChase_TestField((u16 *)&group->common.gate.flags, 4)) {
        group->turn.direction =
            SceneActorChase_RandomDirectionExcept(actor->base.body.direction, randomSamples);
        Mummy_SaveControl(&group->response.saved, actor);
        group->turn.savedDirection = saved;
        SceneActorChase_SetControl(actor, group->turnControl, 0x1B);
        SceneActorChase_SetState(actor, 3, 1, 0);
        group->turn.turnsRemaining = 6;
    }
}

static inline u8 Mummy_Arrive_ResumePlayerPursuit(void *obj)
{
    struct ContactPosition target;
    struct ChaseActor *actor = obj;
    struct SceneActorChaseGroup *group = SceneActorChase_GroupOf(obj);
    struct SceneActorChaseTracking *tracking = &actor->base.tracking;
    s32 cell, player;
    const u16 *randomSamples = gRandomTable;
    void **callback;
    SceneActorChase_SnapToRoute(group->destination, &group->homeRoute);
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
        cell = SceneActorChase_CellAt(&(t)->position);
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
        SceneActorChase_SetBehavior(actor, MUMMY_ACTION_PROBE_NAVIGATION);
    } else {
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        SceneActorChase_SetBehavior(actor, MUMMY_ACTION_CONTACT_RECOVERY);
        SceneActorChase_SnapToRoute(group->destination, &group->homeRoute);
        (group->destination)->y = SceneActorChase_HeightAt(
            SceneActorChase_CellAt(group->destination), group->destination);
        (group->destination)->pad = 0;
    }
    {
        u8 saved = actor->base.body.direction;
        Mummy_BeginTurn_ResumePlayerPursuit(obj, saved, randomSamples);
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

void Mummy_UpdateLeap(void);

void Mummy_RunLeapAttack(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    struct Mummy *body = actor->base.context;
    if (SceneActorControl_TakeStateEntry(actor)) {
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, MUMMY_ANIM_IDLE);
        SceneActorChase_SetControl(actor, Mummy_UpdateLeap, MUMMY_CONTROL_LEAP);
    }
    if (actor->base.stepDone) {
        SceneActorChase_ClearFlagComponent(&body->flags, MUMMY_FLAG_ENGAGED_WALL_PLAYER);
        SceneActorChase_TrackPlayer(actor);
        if (Mummy_Arrive_ResumePlayerPursuit(actor)) {
            SceneActorAnimation_SelectDirectionalEntry(&actor->base, MUMMY_ANIM_IDLE);
            SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAfterDelay, 14);
            SceneActorDelay_Prepare(&group->response, group->common.gate.control, 12, 30);
            SceneActorChase_SetState(actor, 3, 1, 0);
        }
    }
}

/* The attacks (behavior table, state 0 phase 2). Mummy_SelectAttack picks one: the leap
 * (Mummy_RunLeapAttack) within leapDistance, the bomb throw (Mummy_RunBombThrow) beyond it. After
 * the throw the Mummy follows the player's route (Mummy_UpdatePlayerRoute). */

void Mummy_UpdateBombThrow(void);

static inline void Mummy_ClearCheckpointFlags(struct ChaseFlags40 *flags, s32 mask)
{
    flags->bits &= mask;
}

void Mummy_RunBombThrow(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    struct Mummy *body = actor->base.context;
    u32 mask;
    if (Chase_TakeArrived(actor)) {
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, MUMMY_ANIM_IDLE);
        SceneActorChase_SetControl(actor, Mummy_UpdateBombThrow, MUMMY_CONTROL_BOMB_THROW);
    }
    if (actor->base.stepDone) {
        s32 contextBits = MUMMY_FLAG_ENGAGED_WALL_PLAYER;
        SceneActorChase_ClearMotionFlagComponent(actor, 0x100);
        body->flags &= ~contextBits;
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, MUMMY_ANIM_IDLE);
        Mummy_ClearCheckpointFlags((void *)&group->common.gate.flags, ~6);
        mask = MUMMY_FLAG_FOLLOWING_AFTER_THROW;
        body->flags = mask | body->flags;
        SceneActorChase_SetControl(actor, Mummy_UpdatePlayerRoute, MUMMY_CONTROL_PLAYER_ROUTE);
        SceneActorChase_SetBehavior(actor, MUMMY_ACTION_FOLLOW_PLAYER_ROUTE);
        if (!SceneActorChase_TryRoute(actor, group->route, &actor->base.body.position,
                                      &actor->base.body.position)) {
            SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0);
            SceneActorChase_SetState(actor, 3, 0, 0);
        }
    }
}

static void *sMummyBehaviorHandlers[] = {
    Mummy_RunLeapAttack,
    Mummy_RunBombThrow,
};

void Mummy_SetBehaviorTable(struct ChaseActor *actor)
{
    actor->base.behaviorCallbacks = sMummyBehaviorHandlers;
}

s32 Mummy_UpdateFrameTimers(void *);

void SceneActorControl_DispatchControl(void *);

s32 Mummy_UpdateAfterControl(void *);

s32 Mummy_OnUpdate(struct ChaseActor *actor)
{
    u32 mask;
    Mummy_UpdateFrameTimers(actor);
    mask = 0x2000;
    if ((actor->base.motionFlags & mask) || actor->base.hitLockTimer == 0) {
        Callback_InvokeActor(actor, actor->base.stateCallbacks[actor->base.state]);
        SceneActorControl_DispatchControl(actor);
    }
    Mummy_UpdateAfterControl(actor);
    return 1;
}

void SceneActor_UpdateBehaviorCallbacks(void *);

s32 Mummy_OnInteractionUpdate(void *actor)
{
    SceneActor_UpdateBehaviorCallbacks(actor);
    return 0;
}

void SceneActorEffects_ReleaseResources(void *);

s32 Mummy_OnReleaseResources(u8 *p)
{
    SceneActorEffects_ReleaseResources(p);
    return 0;
}

void *Heap_Alloc(s32 size); /* first-fit allocation from gHeapHead; NULL on failure */

void SceneActorRegistry_SetObjectContext(void *, void *, s32, s32);

u32 SceneActorReaction_OnEnemyDefault(void);

void SceneActorReaction_ResolvePlacementDamage(void);

void SceneActorScript_OnCommand(void *actor, const u16 *command);

void SceneActorPlacement_HideActor(void *, s32);

s32 Anim_Step(void *, void *);

void SceneActorBehavior_InstallCallbackTables(void *);

void SceneActorTerrain_ReadScriptParameters(void *);

u8 SceneActorRegistry_LinkActor(void *);

void SceneActorBehavior_InitializeShadow(void *);

u8 Mummy_TryEngageTarget(struct ChaseActor *actor);

void SceneActorPlacement_ResetStateThree(void);

void SceneActorReaction_BeginTargetRecovery(void);

static inline void MummyInit_ResetFlags(void *object)
{
    struct Mummy *actor = object;
    actor->flags = 0;
}

void Mummy_InitProfile(struct ChaseActor *actor);

void Mummy_InitCollision(struct ChaseActor *actor);

void Mummy_SetAlertTable(struct ChaseActor *actor);

void Mummy_SetBehaviorTable(struct ChaseActor *actor);

s32 Mummy_OnUpdate(struct ChaseActor *actor);

void Mummy_TurnTowardRoute(void *);

void Mummy_UpdateWalking(void *);

void Mummy_UpdateIdle(void *);

void Mummy_UpdateDisplacementRecovery(struct ChaseActor *actor, s32 frame);

void Mummy_UpdateHiddenRecovery(struct ChaseActor *actor, s32 frame);

void SceneActorTarget_ResolvePendingObject(void);

void Mummy_ResumeSavedTarget(struct ChaseActor *actor, s32 frame);

void Mummy_OnUnusedState(void);

void Mummy_ReactToTarget(struct ChaseActor *actor);

u8 Mummy_SelectMovementResponse(struct ChaseActor *actor);

void Mummy_OnClearActivityFlag(struct ChaseActor *actor);

s32 Mummy_OnInteractionUpdate(void *);

s32 Mummy_OnReleaseResources(u8 *);

static inline void MummyInit_EnableInitialFlags(struct Mummy *actor)
{
    MonsterInit_SetTargetingFlags(&actor->chase.base.tracking, 1);
    MonsterInit_SetBehaviorFlags(&actor->chase, 0x600000);
    MonsterInit_SetStatusFlags(&actor->chase, 0x8000000);
}

static inline struct Mummy *MummyInit_Context(struct Mummy *actor)
{
    return actor->chase.base.context;
}

static inline void MummyInit_InstallCompletionCallbacks(struct Mummy *mummy)
{
    mummy->chase.base.onMessage = SceneActorScript_OnCommand;
    mummy->chase.base.update = (SceneActorResultCallback)Mummy_OnInteractionUpdate;
    mummy->chase.base.destroy = (SceneActorResultCallback)Mummy_OnReleaseResources;
}

static inline void MummyInit_InitializePaletteRange(struct Mummy *actor, u32 selected,
                                                    u32 alternate, u32 current)
{
    actor->chase.base.alternateOffset = selected;
    actor->chase.base.alternatePalette = MonsterInit_GetPaletteBase(&actor->chase) + alternate;
    actor->chase.base.paletteBank = MonsterInit_GetPaletteBase(&actor->chase) + current;
}

void Mummy_SetActionTable(struct ChaseActor *actor);

void SceneActorEffects_InitAtActorPosition(void *);

void Mummy_UpdateRecoveryWait(void);

u32 Mummy_TryStimulusRoute(struct ChaseActor *a);

s32 Mummy_Init(void *object)
{
    struct Mummy *mummy = object;
    struct Mummy *actor = object;
    struct SceneActorChaseGroup *group = &mummy->chase.group;
    struct Mummy *context;
    // concession-ok(const-local): Both CpuSet fills read the same fixed source word.
    u32 zero;
    struct ContactPosition widgetPosition;
    u32 flag;

    MummyInit_ResetFlags(mummy);
    SceneActorRegistry_SetObjectContext(actor, actor, 0, 1);
    MonsterInit_SetCategory(actor, MONSTER_CATEGORY_MUMMY);
    Mummy_InitProfile(&actor->chase);
    if (MonsterInit_GetDrawableKind(&actor->chase) == 0) {
        u8 *heap;
        actor->chase.base.drawable = Heap_Alloc(sizeof(struct SceneActorAnimationSequenceDrawable));
        Memory_Clear(actor->chase.base.drawable,
                     sizeof(struct SceneActorAnimationSequenceDrawable));
        heap = MonsterInit_Drawable(&actor->chase);
        MonsterInit_InitializeSprite(heap, 0x48DE, 0xA4B2);
        if (MonsterInit_GetCategory(actor) == 0x11 || MonsterInit_GetCategory(actor) == 0x17)
            heap[7] = 1;
        actor->chase.base.body.direction = 0;
    } else {
        u8 *heap;
        actor->chase.base.drawable = Heap_Alloc(sizeof(struct SceneActorAnimationTileDrawable));
        Memory_Clear(actor->chase.base.drawable, sizeof(struct SceneActorAnimationTileDrawable));
        heap = actor->chase.base.drawable;
        MonsterInit_ClearPosition(&zero, &widgetPosition);
        MonsterInit_InitializeWidget(heap, 0xCB05, 0x48DE, &widgetPosition);
        actor->chase.base.animationIndex = 0xFF;
    }
    MonsterInit_InitializePursuitBody(mummy, &zero);
    MonsterInit_ReadPalette(&actor->chase, 0x23, 0x192);
    MummyInit_InitializePaletteRange(actor, MonsterInit_GetPaletteBase(&actor->chase) + 3, 4, 0);
    Mummy_InitCollision(&actor->chase);
    MonsterInit_InstallSequenceCallbacks(
        &actor->chase, Mummy_OnUpdate, Mummy_GetAnimationStepOffset, Mummy_TurnTowardRoute,
        Mummy_UpdateWalking, Mummy_UpdateIdle, Mummy_UpdateHiddenRecovery,
        Mummy_UpdateDisplacementRecovery, Mummy_UpdateDefeat, SceneActorReaction_OnEnemyDefault,
        Mummy_TryEngageTarget, SceneActorTarget_ResolvePendingObject,
        SceneActorReaction_ResolvePlacementDamage, SceneActorPlacement_ResetStateThree);
    MonsterInit_InitializeGroupWithBounds(
        group, &mummy->routeProbe, &mummy->destination, Mummy_UpdateDowned, Mummy_ResumeSavedTarget,
        SceneActorReaction_BeginTargetRecovery, Mummy_OnUnusedState, 3, &actor->chase.base.body);
    SceneActorMovement_ResolveRoutePosition(mummy);
    MonsterInit_SetRouteReset(&actor->chase, Mummy_ResetRevivalMotion);
    MonsterInit_SetReactionGate(&actor->chase, Mummy_ReactToTarget);
    MonsterInit_SetContactCallback(&actor->chase, Mummy_SelectMovementResponse);
    group->responseCallback = Mummy_OnClearActivityFlag;
    group->routeRestoreCallback = Mummy_OnMovementUpdate;
    group->routeChoiceControl = Mummy_UpdateRecoveryWait;
    group->common.fallback = Mummy_TryStimulusRoute;
    actor->chase.base.bounceTenths = 1;
    MummyInit_EnableInitialFlags(actor);
    MonsterInit_MaskColliderFlags(&actor->chase.base.colliderA, ~1);
    SceneActorBehavior_InitializeShadow(actor);
    SceneActorEffects_InitAtActorPosition(mummy);
    SceneActorTerrain_ReadScriptParameters(actor);
    MonsterInit_ReadInitialMode(&mummy->chase);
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
    SceneActorAnimation_SelectDirectionalEntry(&actor->chase.base, 0);
    if (actor->chase.base.drawableKind == 0)
        DisplaySequence_Step(actor->chase.base.drawable);
    else {
        struct SceneActorAnimationTileDrawable *drawable = actor->chase.base.drawable;
        Anim_Step(&drawable->tile, drawable);
    }
    MonsterInit_ClearReceiver(&actor->chase);
    SceneActorBehavior_InstallCallbackTables(actor);
    Mummy_SetActionTable(&actor->chase);
    Mummy_SetAlertTable(&actor->chase);
    Mummy_SetBehaviorTable(&actor->chase);

    mummy->initialTrackingX = actor->chase.base.tracking.x;
    context = MummyInit_Context(actor);
    if (Script_SeekToKeyword(0x42)) {
        context->maxBombSpeed = MonsterInit_ReadHalfword(0x14);
        context->bombFuse = MonsterInit_ReadHalfword(0xB4);
    } else {
        context->maxBombSpeed = 0x14;
        context->bombFuse = 0xB4;
    }
    {
        struct Mummy *context = MummyInit_Context(actor);
        context->leapDistance = Div(actor->chase.base.tracking.range * 3, 10);
        context->initialTrackingRange = actor->chase.base.tracking.range;
    }

    MonsterInit_SaveControl(MonsterInit_SavedControlOf(&actor->chase), &actor->chase);
    MummyInit_InstallCompletionCallbacks(actor);
    if (!SceneActorRegistry_LinkActor(actor))
        return -1;
    return 0;
}

s32 Mummy_Init(void *object);

void Heap_Free(void *);

void Mummy_Create(void)
{
    struct Mummy *p = Heap_Alloc(sizeof(*p));
    if (p != 0) {
        Memory_Clear(p, sizeof(*p));
        if (Mummy_Init(p) < 0) {
            Mummy_OnReleaseResources((u8 *)p);
            Heap_Free(p);
        }
    }
}
