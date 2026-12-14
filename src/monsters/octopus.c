#include "global.h"
#include "player/target_registry/target_registration.h"
#include "scene/actor/scene_actor_drawable_flags.h"
#include "scene/collision/scene_actor_delayed_response.h"
#include "scene/actor/scene_actor_reaction.h"
#include "engine/engine.h"
#include "engine/math/scene_vec.h"
#include "engine/video/display_sequence_inline.h"
#include "scene/motion/scene_actor_chase_reaction.h"
#include "scene/motion/scene_actor_terrain.h"
#include "player/player.h"
#include "monsters/octopus.h"
#include "engine/word_flags.h"
#include "gba/macro.h"
#include "gba/syscall.h"
#include "script/script_utility.h"
#include "engine/ram.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "scene/actor/scene_actor_reset.h"
#include "monsters/ivy/ivy_phase.h"
#include "debug.h"
#include "scene/actor/scene_actor_damage_flash.h"
#include "scene/actor/scene_actor_control_motion.h"
#include "npc/manager/scene_actor_animation.h"
#include "monsters/chase_actor.h"
#include "scene/actor/scene_actor_state.h"
#include "scene/collision/scene_body_api.h"
#include "monsters/scene_actor_init_group.h"
#include "scene/actor/scene_actor_init_dispatch.h"
#include "engine/video/render.h"
#include "engine/engine_globals.h"
#include "monsters/scene_actor_init_primitives.h"
#include "monsters/scene_actor_init_graphics.h"
#include "scene/actor/scene_actor_init_actor.h"
#include "scene/actor/scene_actor_placement.h"
#include "engine/math/movement_curve.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/actor/scene_actor_registry.h"

void SceneActorBehavior_ApplyContactReaction(void *, void *, void *);

void Octopus_OnBodyContact(void *source, void *destination, void *actor)
{
    SceneActorBehavior_ApplyContactReaction(source, destination, actor);
}

void Octopus_OnAttackContact(void)
{
}

/* Up and waving: the body collider is in contact tests (Ivy_UpdateActiveState without the
 * sprite priority write). */

void SceneActorAnimation_SelectDirectionalFlags(struct RoomActor *, s32);

void Octopus_UpdateActiveState(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        actor->base.colliderA.flags =
            (actor->base.colliderA.flags & ~CONTACT_COLLIDER_DISABLED) | CONTACT_COLLIDER_HIDDEN;
        HalfwordFlags_Clear(&actor->base.placementFlags, ROOM_ACTOR_PLACEMENT_HIDDEN);
    }
    SceneActorAnimation_SelectDirectionalFlags(actor, OCTOPUS_ANIM_ACTIVE);
}

static inline void Octopus_ClearHiddenPlacement(u16 *placementFlags)
{
    u32 mask = ~ROOM_ACTOR_PLACEMENT_HIDDEN;
    mask &= *placementFlags;
    *placementFlags = mask;
}

/* Rise out of the cell: shown in front (sprite priority 2), collider on. */
void Octopus_Emerge(struct ChaseActor *actor)
{
    if (SceneActorReaction_TakePrepared(actor)) {
        ((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sprite.priority = 2;
        actor->base.colliderA.responseValue = 0;
        ActorStatus_SetBodyBit(actor, 0);
        actor->base.colliderA.flags =
            (actor->base.colliderA.flags & ~CONTACT_COLLIDER_DISABLED) | CONTACT_COLLIDER_HIDDEN;
        Octopus_ClearHiddenPlacement(&actor->base.placementFlags);
        SceneActorAnimation_SelectDirectionalFlags((void *)actor, OCTOPUS_ANIM_EMERGE);
        Sound_PlaySong(0x2A0);
    }
    if (actor->base.restart) {
        SceneActorChase_SetControl(actor, Octopus_UpdateActiveState, OCTOPUS_CONTROL_ACTIVE);
    }
}

/* Empty; nothing in the ROM was found to install it. */

void Octopus_UpdateIdleState(void)
{
}

void SpriteParticle_SpawnBatch(void *, s32, s32, s32, s32);

void SpriteEffect_SpawnTowardObject(void *, void *, u32, u32, u32, u32);

/* Out of contact tests and placed as hidden (the opposite of Octopus_Emerge's collider write). */
static inline void Octopus_Hide(struct ChaseActor *actor)
{
    struct ContactCollider *collider = &actor->base.colliderA;
    u32 flags = collider->flags;
    u32 mask = CONTACT_COLLIDER_DISABLED;
    mask |= flags;
    mask &= (u16)~CONTACT_COLLIDER_HIDDEN;
    collider->flags = mask;
    {
        u32 hidden = ROOM_ACTOR_PLACEMENT_HIDDEN;
        actor->base.placementFlags = hidden | actor->base.placementFlags;
    }
}

/* A shot at a nearby player (Octopus_WatchForNearbyPlayer found one): an effect flies toward the
 * player with the first attack's values. A target that is a registry actor gets nothing.
 * confidence=low for "shot": the effect's look was not checked. */

void Octopus_ShootAtTarget(struct ChaseActor *actor, s32 frame)
{
    if (SceneActorReaction_TakePrepared(actor)) {
        struct SceneActorBody *target = (void *)actor->base.tracking.target;
        if (target->mode == OCTOPUS_TARGET_ACTOR) {
            SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, OCTOPUS_CONTROL_IDLE);
            SceneActorChase_SetBehavior(actor, OCTOPUS_ACTION_WAIT_HIDDEN);
            return;
        }
        if (target->mode <= 3) {
            struct SceneActorChasePlayer *player = target->owner;
            u32 attack, defense, flags, parameter;
            SpriteParticle_SpawnBatch(&actor->base.body.position, 1, 2, 0, 0x154);
            attack = actor->base.attacks.power[0];
            defense = actor->base.attacks.knockback[0];
            flags = actor->base.attacks.attributes[0];
            parameter = actor->base.attacks.invincibilityFrames[0];
            SpriteEffect_SpawnTowardObject(&actor->base.body, &player->target, attack, defense,
                                           flags, parameter);
            Sound_PlaySong(0x1E0);
        }
        Octopus_Hide(actor);
    }
    if (frame > 60) {
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, OCTOPUS_CONTROL_IDLE);
        SceneActorChase_SetBehavior(actor, OCTOPUS_ACTION_EMERGE_THEN_GRAB);
    }
}

/* Sink back into the cell; when the animation ends, the sprite is hidden (flag 1). */
void Octopus_Submerge(struct ChaseActor *actor)
{
    if (SceneActorReaction_TakePrepared(actor)) {
        u32 flags = actor->base.colliderA.flags;
        u32 mask = CONTACT_COLLIDER_DISABLED;
        mask |= flags;
        mask &= (u16)~CONTACT_COLLIDER_HIDDEN;
        actor->base.colliderA.flags = mask;
        {
            u32 hidden = ROOM_ACTOR_PLACEMENT_HIDDEN;
            hidden |= actor->base.placementFlags;
            actor->base.placementFlags = hidden;
        }
        SceneActorAnimation_SelectDirectionalFlags((void *)actor, OCTOPUS_ANIM_SUBMERGE);
    }
    if (actor->base.restart) {
        actor->base.colliderA.responseValue = 0;
        actor->base.stepDone = 1;
        if (!actor->base.drawableKind)
            ((struct DisplaySequenceSprite *)actor->base.drawable)->flags |= 1;
        else {
            struct AnimSprite *tile =
                &((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile;
            tile->flags |= 1;
        }
    }
}

struct Player;

s32 Player_BeginPositionRequest(struct Player *, struct ContactPosition *, struct ContactPosition *,
                                s32, s32, s32, s32, s32, u32);

void SceneActorReaction_ApplyHitResponse(void *, u32, struct ContactPosition *, u32, u32, u32);

struct SceneActorBody *Octopus_FindAdjacentTarget(struct ChaseActor *, s32);

void Octopus_UpdateHold(struct ChaseActor *actor, s32 frame);

void Octopus_RetractAfterGrab(struct ChaseActor *);

struct OctopusOffset {
    u16 x, y, z, pad;
};

/* Where a held target is put, from the Octopus's position, per hold frame; [1] is mirrored
 * (the Octopus faces the other way). */
static struct OctopusOffset sOctopusCaptureOffsets[2][5] = {{{0x52, 0xFA},
                                                             {0x70, 0x10E, 0xFFFB},
                                                             {0x76, 0x10E, 0xFFFB},
                                                             {0x76, 0x10E, 0xFFFB},
                                                             {0x5C, 0x104, 0xFFFB}},
                                                            {{0xFFE8, 0xFA, 0x52},
                                                             {0xFFEC, 0x10E, 0x6A},
                                                             {0xFFEC, 0x10E, 0x6A},
                                                             {0xFFEC, 0x10E, 0x6A},
                                                             {0xFFEC, 0x10E, 0x6A}}};

static inline void Octopus_GetCaptureFacing(struct ChaseActor *actor, u8 *quadrant, u8 *flip)
{
    s16 side = ((actor->base.body.direction + 0x60) >> 6) & 3;
    if (side > 1) {
        *flip = 1;
        *quadrant = 3 - side;
    } else {
        *flip = 0;
        *quadrant = side;
    }
}

static inline void Octopus_DisableCollider(struct ContactCollider *collider)
{
    collider->flags |= CONTACT_COLLIDER_DISABLED;
    collider->flags &= (u16)~CONTACT_COLLIDER_HIDDEN;
}

/* The collider back in contact tests, the placement no longer hidden (Octopus_Emerge's write). */
static inline void Octopus_EnableContact(struct ChaseActor *actor)
{
    actor->base.colliderA.flags &= (u16)~CONTACT_COLLIDER_DISABLED;
    actor->base.colliderA.flags |= CONTACT_COLLIDER_HIDDEN;
    SceneActorChase_ClearFlagComponent((void *)&actor->base.placementFlags,
                                       ROOM_ACTOR_PLACEMENT_HIDDEN);
}

struct OctopusFrameIndex {
    u16 index;
};

static inline struct OctopusFrameIndex Octopus_ReadFrame(struct DisplaySequenceState *sequence)
{
    struct OctopusFrameIndex value = {0};
    value.index = sequence->index;
    return value;
}

/* The grab: on frame 3 of the animation (after 6 frames of it, 3 for palette variant 1, which
 * also plays it faster) the arm reaches the cell in front. Someone there is caught: the hold
 * starts and the target is moved into the arm. Nobody: the arm retracts. */
void Octopus_UpdateGrabAttack(struct ChaseActor *actor)
{
    struct DisplaySequenceState *sequence;
    struct SceneActorBody *target;
    struct ContactPosition heldPosition;
    u8 quadrant, flip;
    u32 started;
    s32 reachFrames;
    u16 *paletteVariant;

    sequence = &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence;
    started = SceneActorReaction_TakePrepared(actor);
    paletteVariant = &actor->base.paletteOffset;
    if (started) {
        SceneActorAnimation_SelectDirectionalEntry((void *)actor, OCTOPUS_ANIM_GRAB);
        if (*paletteVariant == 1)
            Anim_SetDurationScale(sequence, 0x30);
    }
    if (sequence->index == 3 && sequence->elapsed == 0)
        Sound_PlaySong(0x1DD);

    if (*paletteVariant == 1)
        reachFrames = 3;
    else
        reachFrames = 6;

    if (Octopus_ReadFrame(sequence).index == 3 && sequence->elapsed > reachFrames) {
        Octopus_DisableCollider(&actor->base.colliderA);
        MonsterInit_SetMotionFlags(actor, ROOM_ACTOR_PLACEMENT_HIDDEN);
        if (Octopus_FindAdjacentTarget(actor, 0)) {
            SceneActorChase_SetControl(actor, Octopus_UpdateHold, OCTOPUS_CONTROL_HOLD);
            SceneActorChase_SetState(actor, SCENE_ACTOR_STATE_ACTIVE, 2, OCTOPUS_BEHAVIOR_HOLD);
            SceneActorAnimation_SelectDirectionalFlags((void *)actor, OCTOPUS_ANIM_HOLD);

            Octopus_GetCaptureFacing(actor, &quadrant, &flip);
            heldPosition.x =
                actor->base.body.position.x + sOctopusCaptureOffsets[flip][sequence->index].x;
            heldPosition.y =
                actor->base.body.position.y + sOctopusCaptureOffsets[flip][sequence->index].y;
            heldPosition.z =
                actor->base.body.position.z + sOctopusCaptureOffsets[flip][sequence->index].z;
            target = (void *)actor->base.tracking.target;
            if (target->mode <= 3) {
                Player_BeginPositionRequest(gPlayers[target->mode], (void *)&heldPosition, 0, 0,
                                            flip, 0, 0, 0, 0);
            } else if (target->mode == OCTOPUS_TARGET_ACTOR) {
                struct ChaseActor *victim = target->owner;
                victim->base.colliderA.responseValue = 0;
                SceneActorTerrain_ClearCollisionTimers((void *)victim);
                SceneActorChase_ClearMotionFlagComponent(victim, 0x20);
                SceneActorReaction_ApplyHitResponse(victim, 0, &heldPosition, 0, flip, 0);
            }
            return;
        }
    } else if (Octopus_ReadFrame(sequence).index <= 1) {
        Octopus_EnableContact(actor);
    } else {
        actor->base.colliderA.flags |= CONTACT_COLLIDER_DISABLED;
        actor->base.colliderA.flags &= (u16)~CONTACT_COLLIDER_HIDDEN;
        MonsterInit_SetMotionFlags(actor, ROOM_ACTOR_PLACEMENT_HIDDEN);
    }

    if (actor->base.restart) {
        Octopus_EnableContact(actor);
        SceneActorChase_SetControl(actor, Octopus_RetractAfterGrab, OCTOPUS_CONTROL_RETRACT);
        SceneActorChase_SetState(actor, SCENE_ACTOR_STATE_ACTIVE, 2, OCTOPUS_BEHAVIOR_RETRACTED);
    }
}

void Octopus_RetractAfterGrab(struct ChaseActor *actor)
{
    if (SceneActorReaction_TakePrepared(actor)) {
        actor->base.colliderA.flags =
            (actor->base.colliderA.flags & ~CONTACT_COLLIDER_DISABLED) | CONTACT_COLLIDER_HIDDEN;
        HalfwordFlags_Clear(&actor->base.placementFlags, ROOM_ACTOR_PLACEMENT_HIDDEN);
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, OCTOPUS_ANIM_RETRACT);
    }
    if (actor->base.restart) {
        SceneActorChase_SetControl(actor, Octopus_UpdateActiveState, OCTOPUS_CONTROL_ACTIVE);
        SceneActorChase_SetBehavior(actor, OCTOPUS_ACTION_COOL_DOWN);
    }
}

s32 Div(s32, s32);

s32 Mod(s32, s32);

u8 *TerrainModifiers_FindCellOverride(s32, s32);

s32 Player_ApplyPositionRequest(struct Player *, struct ContactPosition *, s32, u32, s32, s32, s32,
                                u32);

void SceneHud_SetTimedState(u32, s32, u32, u32, u32, u32);

void DamageNumberDisplay_Show(void *, u32, s32, void *, void *, u32);

u32 Octopus_GetHeldPose(struct ChaseActor *);

/* Row stride of the current terrain map, in cells (SceneActorTerrain_Width, which as an inline
 * call orders the switch's tails differently). */
#define MAP_WIDTH (((struct TerrainGrid *)gTerrainMap->cells)->width)

/* The center of a terrain cell, on its floor. */
static inline void CellCenter(struct ContactPosition *out, u32 cell)
{
    s32 x = Mod(cell, MAP_WIDTH);
    s32 z = Div(cell, MAP_WIDTH);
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

static inline void ResetState(struct ChaseActor *actor, u32 s)
{
    actor->base.state = s;
    actor->base.phase = 0;
    actor->base.behavior = 0;
    actor->base.stateTimer = 0;
    actor->base.stateEntered = 1;
}

static inline void Facing(struct ChaseActor *actor, u8 *quadrant, u8 *flip)
{
    s32 side = ((actor->base.body.direction + 0x60) >> 6) & 3;
    if (side > 1) {
        *flip = 1;
        *quadrant = 3 - side;
    } else {
        *flip = 0;
        *quadrant = side;
    }
}

static inline s32 WrapCounter(s32 n)
{
    return n - 256;
}

static inline void FacingAngle(struct ChaseActor *actor, u8 *angle)
{
    s32 turn = (actor->base.body.direction + 0x20) & 0xFF;
    s32 quadrant = turn >= 0 ? turn >> 6 : -(-turn >> 6);
    *angle = quadrant << 6;
}

static inline u8 IsDead(struct Player *player)
{
    if (player->life == 0)
        return 1;
    return 0;
}

/* The hold: the target follows the arm (sOctopusCaptureOffsets). Every `interval` frames a held
 * player is squeezed (the second attack's values); a player who is dead, or has pressed the d-pad
 * more than `escapePresses` times since the hold began, is let go onto the Octopus's cell. The
 * hold ends after 180 frames (stepDone; Octopus_WaitThenThrow takes over). */
void Octopus_UpdateHold(struct ChaseActor *actor, s32 frame)
{
    struct Octopus *context = actor->base.context;
    void *group = &actor->group;
    struct DisplaySequenceState *sequence =
        &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence;
    struct SceneActorBody *target;
    u8 quadrant, flip;
    struct ContactPosition position;
    s32 index;
    if (SceneActorReaction_TakePrepared(actor)) {
        context->startPresses = gPlayers[0]->facingChangeEffects;
        {
            u32 flags = actor->base.colliderA.flags;
            u32 mask = CONTACT_COLLIDER_DISABLED;
            mask |= flags;
            mask &= (u16)~CONTACT_COLLIDER_HIDDEN;
            actor->base.colliderA.flags = mask;
        }
        {
            u32 hidden = ROOM_ACTOR_PLACEMENT_HIDDEN;
            hidden |= actor->base.placementFlags;
            actor->base.placementFlags = hidden;
        }
    }
    target = (void *)actor->base.tracking.target;
    Facing(actor, &quadrant, &flip);
    if (target->mode <= 3) {
        if (sequence->elapsed + 1 >= sequence->duration) {
            index = sequence->index + 1;
            if (index >= sequence->frameCount)
                index = 0;
        } else
            index = sequence->index;
    } else
        index = sequence->index;
    position.x = actor->base.body.position.x + sOctopusCaptureOffsets[flip][index].x;
    position.y = actor->base.body.position.y + sOctopusCaptureOffsets[flip][index].y;
    position.z = actor->base.body.position.z + sOctopusCaptureOffsets[flip][index].z;
    if (target->mode == OCTOPUS_TARGET_ACTOR) {
        ((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sprite.priority = 2;
        SceneActorReaction_ApplyHitResponse(target->owner, 0, &position, 0, flip, 0);
        goto animate;
    }
    if (target->mode > 3)
        goto animate;
    {
        struct Player *player;
        ((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sprite.priority = 1;
        player = target->owner;
        if (Mod(frame, context->interval) == 0) {
            s32 start, presses, pressed;
            if (IsDead(player))
                goto release;
            start = context->startPresses;
            presses = gPlayers[0]->facingChangeEffects;
            if (presses < start) {
                pressed = presses - (WrapCounter(start));
            } else
                pressed = presses - start;
            if (pressed > context->escapePresses) {
            release:
                FacingAngle(actor, &quadrant);
                CellCenter((void *)&position, actor->base.terrainCell);
                Player_ApplyPositionRequest(player, (struct ContactPosition *)&position, 0x40,
                                            quadrant, 0x3C, 0, 0, 0);
                MonsterInit_SetState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, OCTOPUS_ACTION_SINK);
                SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, OCTOPUS_CONTROL_IDLE);
                return;
            }
            {
                u32 status = Octopus_GetHeldPose(actor);
                u32 request = actor->base.attacks.power[1];
                u32 option = actor->base.attacks.attributes[1];
                Player_BeginPositionRequest(player, (struct ContactPosition *)&position, 0, status, flip,
                                            0, 0, request, option);
            }
        } else {
            Player_BeginPositionRequest(player, (struct ContactPosition *)&position, 0,
                                        Octopus_GetHeldPose(actor), flip, 0, 0, 0, 0);
        }
    }
animate:
    SceneActorAnimation_SelectDirectionalFlags((void *)actor, OCTOPUS_ANIM_HOLD);
    if (sequence->index == 0 && sequence->elapsed == 0)
        Sound_PlaySong(0x1DE);
    if (frame > 0xB4) {
        actor->base.stepDone = 1;
        ((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sprite.priority = 1;
    }
}

/* Where the held target is put during the throw (lifted over the head, then down), per frame;
 * [1] is mirrored. */
static struct OctopusOffset sOctopusThrowOffsets[2][2] = {{{0x1C, 0xFA, 0x30}, {0x26, 0, 0x18}},
                                                          {{0x2A, 0xFA, 0x30}, {0xC, 0, 0x18}}};

void *SceneActorRegistry_FindById(u32);

/* The throw: the held target is lifted over the Octopus and brought down in front of it. When
 * the animation ends a player lands (pose 3, the landing flag) and an actor is hit (reaction 2). */
void Octopus_ThrowCapturedTarget(struct ChaseActor *actor)
{
    u32 flags;
    u32 mask;
    u32 hidden;
    struct DisplaySequenceState *sequence =
        &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence;
    struct SceneActorBody *target;
    s32 index;
    u8 quadrant, flip;
    struct ContactPosition position;
    void *victim;
    void *player;
    if (SceneActorReaction_TakePrepared(actor)) {
        SceneActorAnimation_SelectDirectionalFlags((void *)actor, OCTOPUS_ANIM_THROW);
        flags = actor->base.colliderA.flags;
        mask = CONTACT_COLLIDER_DISABLED;
        mask |= flags;
        mask &= (u16)~CONTACT_COLLIDER_HIDDEN;
        actor->base.colliderA.flags = mask;
        hidden = ROOM_ACTOR_PLACEMENT_HIDDEN;
        actor->base.placementFlags = hidden | actor->base.placementFlags;
    }
    target = (void *)actor->base.tracking.target;
    if (target->mode <= 3 && sequence->elapsed + 1 >= sequence->duration) {
        index = sequence->index + 1;
        if (index >= sequence->frameCount)
            index = 0;
    } else
        index = sequence->index;
    Facing(actor, &quadrant, &flip);
    position.x = actor->base.body.position.x + sOctopusThrowOffsets[flip][index].x;
    position.y = actor->base.body.position.y + sOctopusThrowOffsets[flip][index].y;
    position.z = actor->base.body.position.z + sOctopusThrowOffsets[flip][index].z;
    if (target->mode & OCTOPUS_TARGET_ACTOR) {
        victim = target->owner;
        SceneActorReaction_ApplyHitResponse(victim, 1, &position, 0, flip, 0);
    } else if (target->mode <= 3) {
        player = target->owner;
        Player_BeginPositionRequest(player, (void *)&position, 0, 3, flip, 0, 0, 0, 0);
    }
    if (actor->base.restart) {
        actor->base.stepDone = 1;
        ((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sprite.priority = 2;
        ActorStatus_SetBodyBit(actor, 1);
        Sound_PlaySong(0x1E0);
        if (target->mode & OCTOPUS_TARGET_ACTOR) {
            victim = SceneActorRegistry_FindById(target->id);
            SceneActorReaction_ApplyHitResponse(victim, 2, &position, 0, 0, 0);
            SpriteParticle_SpawnBatch(&actor->base.body.position, 1, 2, 0, 0x154);
        } else if (target->mode <= 3) {
            player = target->owner;
            Player_BeginPositionRequest(player, (void *)&position, 0, 3, flip, 0, 1, 0, 0);
            SpriteParticle_SpawnBatch(&actor->base.body.position, 1, 1, 0, 0x154);
        }
    }
}

/* The terrain cell under a position, 0 off the map. */
static inline u32 CellIndex(struct ContactPosition *position)
{
    s32 x = position->x >> 8, z = position->z >> 8;
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        return 0;
    return gTerrainMap->rows[z] + x;
}

/* The floor height at a position: the cell's height (low nibble), less the position's low byte
 * across a slope (shape 1 slopes along z, 2 along x). */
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
    height -= (u8)position->z;
    goto done;
slopeX:
    height -= (u8)position->x;
done:
    return height;
}

void SceneActorBehavior_PlayReactionSound(void *);

void Camera_RequestShake(u32);

void SceneActorReaction_RestoreAlternateAfterDelay(void);

static inline void SetPaletteBank(struct ChaseActor *actor, u32 bank)
{
    if (actor->base.drawableKind == 0)
        AnimData_SelectPaletteBank(
            ((struct SceneActorRegistrySequenceDrawable *)actor->base.drawable)->animation, bank);
    else
        ((struct SceneActorRegistryTileDrawable *)actor->base.drawable)->palette =
            gPaletteBankData + bank * 32;
}

/* The slam: the Octopus drops to its home point with the target. On frames 60 and 90 the target
 * is hit (the third attack's values for a player) and the camera shakes before each hit (20,
 * then 40). After 120 frames the target is let go onto the Octopus's cell and it sinks. */
void Octopus_SlamCapturedTarget(struct ChaseActor *actor, s32 frame)
{
    struct SceneActorChaseGroup *group;
    struct SceneActorRegistrySequenceDrawable *drawable = actor->base.drawable;
    struct SceneActorBody *target;
    struct ContactPosition position;
    struct Player *player;
    void *victim;
    struct ContactPosition *dest;
    struct SceneActorRegistryRoute *link;
    group = &actor->group;
    if (SceneActorReaction_TakePrepared(actor)) {
        SceneActorAnimation_SelectProfileEntry(actor, OCTOPUS_ANIM_SINK);
        Octopus_Hide(actor);
        dest = &actor->base.body.position;
        link = &group->homeRoute;
        dest->x = link->point->x;
        dest->z = link->point->z;
        dest->y = CellHeight(dest, CellIndex(dest));
        drawable->position = actor->base.body.position;
    }
    target = (void *)actor->base.tracking.target;
    if (frame == 60 || frame == 90) {
        ActorStatus_SetBodyBit(actor, 0);
        SceneActorDamage_Flash(actor);
        SceneActorChase_SetActorFlags(actor, 0x8000);
        if (target->mode <= 3) {
            u32 request, option;
            player = target->owner;
            request = actor->base.attacks.power[2];
            option = actor->base.attacks.attributes[2];
            Player_BeginPositionRequest(player, (void *)&actor->base.body.position, 0, 0, 0, 0, 1,
                                        request, option);
            Sound_PlaySong(0xE6);
        } else if (target->mode & OCTOPUS_TARGET_ACTOR) {
            victim = target->owner;
            SceneActorReaction_ApplyHitResponse(victim, 2, &position, 0, 0, 0);
            SceneActorBehavior_PlayReactionSound(victim);
        }
    } else
        ActorStatus_SetBodyBit(actor, 1);
    if ((u32)(frame - 51) <= 8)
        Camera_RequestShake(20);
    if ((u32)(frame - 81) <= 8)
        Camera_RequestShake(40);
    if (frame > 120) {
        ActorStatus_SetBodyBit(actor, 1);
        if (target->mode & OCTOPUS_TARGET_ACTOR) {
            victim = target->owner;
            SceneActorReaction_ApplyHitResponse(victim, 2, &position, 0, 0x40, 0);
        } else if (target->mode <= 3) {
            s32 turn, angle;
            player = target->owner;
            turn = (actor->base.body.direction + 0x20) & 0xFF;
            angle = (turn >= 0 ? turn >> 6 : -(-turn >> 6)) << 6;
            CellCenter((void *)&position, actor->base.terrainCell);
            Player_ApplyPositionRequest(player, (void *)&position, 0x80, angle, 60, 0, 0, 0);
            SpriteParticle_SpawnBatch(&actor->base.body.position, 1, 1, 1, 0x154);
            Sound_PlaySong(0x1DF);
        }
        SceneActorAnimation_SelectDirectionalFlags(actor, OCTOPUS_ANIM_SUBMERGE);
        SceneActorDelay_Prepare(&group->response, SceneActorControl_OnIdle, 1, 60);
        SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAlternateAfterDelay,
                                   OCTOPUS_CONTROL_DELAY);
        SceneActorChase_SetState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
        actor->base.body.position.x += 32;
        actor->base.body.position.z += 32;
        drawable->position = actor->base.body.position;
    }
}

void SceneActorTerrain_DisableCollision(void *);

/* Script command 9: sink and go back to the home point, dimmed (palette bank + 3) behind
 * everything, without terrain collision. */
void Octopus_ReturnToRoutePoint(struct ChaseActor *actor)
{
    if (SceneActorReaction_TakePrepared(actor)) {
        struct SceneActorChaseGroup *group = &actor->group;
        u16 *bank;
        struct ContactPosition *dest;
        Octopus_Hide(actor);
        SceneActorAnimation_SelectProfileEntry(actor, OCTOPUS_ANIM_SINK);
        {
            u32 dimBank = actor->base.basePaletteBank + 3;
            u32 kind = actor->base.drawableKind;
            bank = &actor->base.basePaletteBank;
            if (kind == 0)
                AnimData_SelectPaletteBank(
                    ((struct SceneActorRegistrySequenceDrawable *)actor->base.drawable)->animation,
                    dimBank);
            else
                ((struct SceneActorRegistryTileDrawable *)actor->base.drawable)->palette =
                    gPaletteBankData + dimBank * 32;
        }
        ActorStatus_SetBodyBit(actor, 1);
        ((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sprite.priority = 3;
        SpriteParticle_SpawnBatch(&actor->base.body.position, 1, 2, 1, 0x154);
        Sound_PlaySong(0x1D9);
        SceneActorTerrain_DisableCollision(actor);
        {
            u16 *offset = &actor->base.paletteOffset;
            SetPaletteBank(actor, (*bank + *offset));
        }
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, OCTOPUS_CONTROL_IDLE);
        SceneActorChase_SetState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
        dest = &actor->base.body.position;
        {
            struct SceneActorRegistryRoute *link = &group->homeRoute;
            dest->x = link->point->x;
            dest->z = link->point->z;
            dest->y = CellHeight(dest, CellIndex(dest));
        }
        if (actor->base.drawableKind == 0)
            ((struct SceneActorRegistrySequenceDrawable *)actor->base.drawable)->position =
                actor->base.body.position;
        else
            ((struct SceneActorRegistryTileDrawable *)actor->base.drawable)->position =
                actor->base.body.position;
    }
}

/* Hit: the hit animation (its first frame held for up to 17 frames) out of contact, then
 * Octopus_Submerge and the withdrawn state's last step. */
void Octopus_UpdateStagger(struct ChaseActor *actor, s32 frame)
{
    u32 flags;
    u32 mask;
    u32 hidden;
    struct DisplaySequenceState *sequence =
        &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence;
    if (SceneActorReaction_TakePrepared(actor)) {
        SceneActorAnimation_SelectDirectionalFlags((void *)actor, OCTOPUS_ANIM_HIT);
        actor->base.restart = 0;
        flags = actor->base.colliderA.flags;
        mask = CONTACT_COLLIDER_DISABLED;
        mask |= flags;
        mask &= (u16)~CONTACT_COLLIDER_HIDDEN;
        actor->base.colliderA.flags = mask;
        hidden = ROOM_ACTOR_PLACEMENT_HIDDEN;
        actor->base.placementFlags = hidden | actor->base.placementFlags;
        {
            u32 flags = 0x20;
            flags |= actor->base.motionFlags;
            actor->base.motionFlags = flags;
        }
    }
    {
        u32 flags = 0x10;
        flags |= actor->base.reactionFlags;
        actor->base.reactionFlags = flags;
    }
    if (frame <= 17 && sequence->index == 0) {
        if (sequence->elapsed == (sequence->duration != 0) && sequence->duration != 1)
            sequence->elapsed = 0;
    }
    if (actor->base.restart) {
        actor->base.stepDone = 0;
        SceneActorChase_ClearMotionFlagComponent(actor, 0x20);
        {
            u32 *field = &actor->base.behaviorFlags;
            u32 mask = ~0x80;
            *field &= mask;
        }
        SceneActorChase_SetControl(actor, Octopus_Submerge, OCTOPUS_CONTROL_SUBMERGE);
        SceneActorChase_SetState(actor, SCENE_ACTOR_STATE_WITHDRAWN, 0, OCTOPUS_WITHDRAWN_FINISH);
        actor->base.body.direction = actor->base.tracking.heading;
    }
}

void SceneActorBehavior_CallDropScript(void *);

void SceneActorPlacement_PlayCategoryEventSound(void *);

void *Bestiary_GetEntryForActor(u32, u32);

void Bestiary_UnlockEntry(void *);

void SceneActorRegistry_SendToActorId(u8, void *, u16);

extern s16 gSineTable[];

static inline u16 Octopus_RandomSample(const u16 *table)
{
    u32 index = (gRandomIndex + 1) & 1023;
    gRandomIndex = index;
    index *= 2;
    return *(const u16 *)((u32)table + index);
}

static inline u16 Octopus_RandomSpeed(void)
{
    return (Octopus_RandomSample(gRandomTable) & 7) + 0x48;
}

static inline u32 Octopus_SpinSpeed(u32 value)
{
    return value | ~0x1F;
}

struct OctopusDefeatMessage {
    u16 kind, value;
};

static inline void Octopus_MessageValue(void *object, u16 value)
{
    struct OctopusDefeatMessage *message = object;
    message->value = value;
}

static inline void Octopus_EnableDefeatMotion(struct ChaseActor *actor, u16 bit, u16 **component)
{
    u16 *field = &actor->base.motionFlags;
    *component = field;
    *field = bit | *field;
}

/* Defeat: knocked into the air spinning (a random speed of at least 10 either way), falling 8
 * every 4 frames. On landing: drop script, defeat script, bestiary entry, and message 8 to the
 * holder actor; then the withdrawn state hides it. */
/* Defeat: knocked into the air spinning (a random speed of at least 10 either way), falling 8
 * every 4 frames. On landing: drop script, defeat script, bestiary entry, and message 8 to the
 * holder actor; then the withdrawn state hides it.
 * The spin speed is defeatMotion.spinSpeed (struct Octopus). Written as a member, its store
 * allocates registers differently, so it is still reached by byte offset here. */
void Octopus_UpdateDefeat(struct ChaseActor *actor, s32 frame)
{
    u8 *context = actor->base.context;
    struct DisplaySequenceSprite *drawable = actor->base.drawable;
    s32 values[8];
    if (SceneActorReaction_TakePrepared(actor)) {
        SceneActorAnimation_SelectDirectionalFlags((void *)actor, OCTOPUS_ANIM_HIT);
        Octopus_DisableCollider(&actor->base.colliderA);
        {
            u32 hidden = ROOM_ACTOR_PLACEMENT_HIDDEN;
            actor->base.placementFlags = hidden | actor->base.placementFlags;
        }
        SceneActorChase_ClearMotionFlagComponent(actor, 0x40);
        {
            u8 k1 = 1;
            actor->base.health = k1;
        }
        actor->base.heightOffset = 0;
        Memory_Clear(&((struct Octopus *)context)->defeatMotion, sizeof(struct OctopusDefeatMotion));
        {
            s32 speed;
            actor->base.secondaryMotion.y = Octopus_RandomSpeed();
            *((s16 *)((context) + 0x62A)) = Octopus_SpinSpeed(Octopus_RandomSample(gRandomTable));
            actor->base.bounceTenths = 0;
            speed = *((s16 *)((context) + 0x62A));
            if (speed < 0)
                speed = -speed;
            if (speed < 10)
                *((s16 *)((context) + 0x62A)) = 10;
        }
        ActorStatus_SetDrawableFlags(actor, 2);
        SceneActorPlacement_PlayCategoryEventSound(actor);
    }
    drawable->attribute += context[0x62A];
    {
        u32 angle = (0x1A0 - drawable->attribute) & 0xFF;
        drawable->position.z -= (gSineTable[angle & 0xFF] * 33) >> 11;
        drawable->position.x -= (gSineTable[(angle + 0x40) & 0xFF] * 33) >> 11;
    }
    {
        u8 k2 = 0x10;
        if (actor->base.statusFlags & k2) {
            u16 *flags;
            struct ContactPosition *pos;
            Octopus_EnableDefeatMotion(actor, 0x40, &flags);
            actor->base.health = 0;
            pos = &actor->base.body.position;
            SpriteParticle_SpawnBatch(pos, 1, 2, 0, 0x154);
            Sound_PlaySong(0x1D8);
            ActorStatus_SetDrawableFlags(actor, 1);
            ActorStatus_ClearDrawableFlags(actor, 2);
            SceneActorBehavior_CallDropScript(actor);
            {
                u16 script = (u16)actor->base.defeatScript;
                if (script) {
                    struct ScriptUtilityArguments arguments;
                    values[0] = pos->x;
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
            }
            if ((!HalfwordFlags_Test(0x4000, flags)) && (((u32)(actor->base.category - 11)) > 2))
                Bestiary_UnlockEntry(
                    Bestiary_GetEntryForActor(actor->base.category, actor->base.paletteOffset));
            SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, OCTOPUS_CONTROL_IDLE);
            SceneActorChase_SetTypedState(actor, SCENE_ACTOR_STATE_WITHDRAWN, 0,
                                          OCTOPUS_WITHDRAWN_HIDE);
            {
                struct Octopus *linked = actor->base.context;
                struct OctopusDefeatMessage *message = (void *)values;
                message->kind = 8;
                Octopus_MessageValue(message, 0);
                if (linked->holderActorId)
                    SceneActorRegistry_SendToActorId(15, values, linked->holderActorId);
            }
        } else if (Mod(frame, 4) == 0)
            actor->base.secondaryMotion.y -= 8;
    }
}

s32 Octopus_DisableAttackCollider(struct ChaseActor *actor)
{
    struct ContactCollider *collider = &actor->base.colliderB;
    collider->flags |= CONTACT_COLLIDER_DISABLED;
    return 1;
}

void Collider_SetPosition(void *, void *, u32);

s32 Octopus_UpdateBodyColliderPosition(struct ChaseActor *actor)
{
    Collider_SetPosition(&actor->base.colliderA, &actor->base.body.position, 0);
    return 1;
}

void Octopus_Emerge(struct ChaseActor *actor);

/* Hidden in the cell: someone on the cell in front makes it rise (then wait to grab); after 60
 * frames with no one it watches for a player further off. */
void Octopus_WaitHiddenForTarget(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        struct ContactCollider *collider = &actor->base.colliderA;
        u16 flags = CONTACT_COLLIDER_DISABLED | collider->flags;
        collider->flags = flags & (u16)~CONTACT_COLLIDER_HIDDEN;
        HalfwordFlags_Set(ROOM_ACTOR_PLACEMENT_HIDDEN, &actor->base.placementFlags);
        ActorStatus_SetBodyBit(actor, 1);
    }
    if (Octopus_FindAdjacentTarget(actor, 1) == 0) {
        if ((s32)actor->base.stateTimer > 60)
            SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 2, OCTOPUS_BEHAVIOR_WATCH);
        else
            actor->base.stateTimer++;
    } else {
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0,
                                     OCTOPUS_ACTION_WAIT_ADJACENT);
        SceneActorChase_SetControl(actor, Octopus_Emerge, OCTOPUS_CONTROL_EMERGE);
    }
}

void SceneActorControl_OnIdle(u8 *);

void Octopus_UpdateGrabAttack(struct ChaseActor *actor);

/* Rise, then grab whoever is on the cell in front; up for 180 frames with no one, sink. */
void Octopus_EmergeThenGrab(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        SceneActorChase_SetControl(actor, (void *)Octopus_Emerge, OCTOPUS_CONTROL_EMERGE);
        actor->base.restart = 0;
    }
    if (actor->base.restart || actor->base.controlKind == OCTOPUS_CONTROL_ACTIVE) {
        if (Octopus_FindAdjacentTarget(actor, 1)) {
            ActorStatus_SetBodyBit(actor, 0);
            SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
            SceneActorChase_SetControl(actor, (void *)Octopus_UpdateGrabAttack, OCTOPUS_CONTROL_GRAB);
        }
        if (actor->base.controlKind == OCTOPUS_CONTROL_ACTIVE && (s32)actor->base.stateTimer > 180) {
            SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, OCTOPUS_ACTION_SINK);
            SceneActorChase_SetControl(actor, (void *)SceneActorControl_OnIdle, OCTOPUS_CONTROL_IDLE);
            return;
        }
    }
    actor->base.stateTimer++;
}

void *Octopus_FindNearbyPlayer(struct ChaseActor *actor);

void Octopus_ShootAtTarget(struct ChaseActor *actor, s32 frame);

static inline u8 TakeReset(struct ChaseActor *actor)
{
    u8 *flag = &actor->base.stateEntered;
    if (*flag) {
        *flag = 0;
        return 1;
    }
    return 0;
}

/* A player in range (Octopus_FindNearbyPlayer) is shot at; after 300 frames, or when someone
 * stands on the cell in front, it goes back to waiting hidden. */
void Octopus_WatchForNearbyPlayer(struct ChaseActor *actor)
{
    void *target;
    SceneActorControl_TakeStateEntry(actor);
    target = Octopus_FindNearbyPlayer(actor);
    if (target) {
        actor->base.tracking.target = target;
        SceneActorChase_SetControl(actor, Octopus_ShootAtTarget, OCTOPUS_CONTROL_SHOOT);
        SceneActorChase_SetState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
    } else {
        if ((s32)actor->base.stateTimer > 300 || Octopus_FindAdjacentTarget(actor, 1)) {
            SceneActorChase_SetBehavior(actor, OCTOPUS_ACTION_WAIT_HIDDEN);
            SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, OCTOPUS_CONTROL_IDLE);
        }
        actor->base.stateTimer++;
    }
}

s32 Math_Atan2(s32, s32);

/* Up and waiting: someone on the cell in front for 30 frames is grabbed (turned toward first);
 * more than targetMissLimit frames with no one and it sinks. */
void Octopus_WaitForAdjacentTarget(struct ChaseActor *actor)
{
    struct Octopus *context = actor->base.context;
    struct SceneActorBody *target = (void *)actor->base.tracking.target;
    s32 found;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered))
        context->targetMissFrames = 0;
    found = Octopus_FindAdjacentTarget(actor, 1);
    if (!found) {
        if (context->targetMissFrames > context->targetMissLimit)
            ResetState(actor, SCENE_ACTOR_STATE_ACTIVE);
        else
            context->targetMissFrames++;
    } else
        context->targetMissFrames = 0;
    if ((s32)actor->base.stateTimer > 30 && context->targetMissFrames == 0) {
        struct ContactPosition *position = &actor->base.body.position;
        actor->base.body.direction =
            Math_Atan2(target->position.x - position->x, target->position.z - position->z);
        SceneActorChase_SetState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
        SceneActorChase_SetControl(actor, Octopus_UpdateGrabAttack, OCTOPUS_CONTROL_GRAB);
    }
    actor->base.stateTimer++;
}

/* Sink, then rest 30 frames under the delay control before the next action. */
void Octopus_SinkThenRest(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        SceneActorChase_SetControl(actor, Octopus_Submerge, OCTOPUS_CONTROL_SUBMERGE);
        actor->base.stepDone = 0;
    }
    if (actor->base.stepDone) {
        SceneActorDelay_Prepare(&actor->group.response, SceneActorControl_OnIdle, 1, 30);
        SceneActorChase_SetState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
        SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAlternateAfterDelay,
                                   OCTOPUS_CONTROL_DELAY);
    }
}

void Octopus_WaitForHold(struct ChaseActor *actor)
{
    SceneActorControl_TakeStateEntry(actor);
    if (actor->base.stepDone) {
        SceneActorChase_SetControl(actor, Octopus_UpdateHold, OCTOPUS_CONTROL_HOLD);
        SceneActorChase_SetPhase(actor, 2, OCTOPUS_BEHAVIOR_HOLD);
    } else
        actor->base.stateTimer++;
}

void Octopus_StayRetracted(struct ChaseActor *actor)
{
    if (actor->base.stateEntered != 0)
        actor->base.stateEntered = 0;
}

/* Count frames; after 60, restart the phase (the count still advances).
   The empty test of the taken flag is what the sibling Ivy_WaitLimitThenResetPhase needs
   too: without it cse carries values across and reload picks other
   registers. */

void Octopus_WaitThenResetPhase(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        DEBUG_PRINT();
    }
    if ((s32)actor->base.stateTimer > 60)
        Ivy_ResetPhase((u8 *)actor);
    actor->base.stateTimer++;
}

void Octopus_ThrowCapturedTarget(struct ChaseActor *actor);

void Octopus_WaitThenThrow(struct ChaseActor *actor)
{
    SceneActorControl_TakeStateEntry(actor);
    if (actor->base.stepDone) {
        SceneActorChase_SetControl(actor, Octopus_ThrowCapturedTarget, OCTOPUS_CONTROL_THROW);
        SceneActorChase_SetPhase(actor, 2, OCTOPUS_BEHAVIOR_THROW);
    }
}

void Octopus_SlamCapturedTarget(struct ChaseActor *actor, s32 frame);

void Octopus_WaitThenSlam(struct ChaseActor *actor)
{
    SceneActorControl_TakeStateEntry(actor);
    if (actor->base.stepDone) {
        SceneActorChase_SetControl(actor, Octopus_SlamCapturedTarget, OCTOPUS_CONTROL_SLAM);
        SceneActorChase_SetPhase(actor, 2, OCTOPUS_BEHAVIOR_FINISHING);
    }
}

void Octopus_StayUntilIdle(struct ChaseActor *actor)
{
    if (actor->base.stateEntered != 0)
        actor->base.stateEntered = 0;
}

/* Withdrawn: wait the gate duration (keyword 'l'), then go back to waiting hidden
   (see Ivy_WaitLimitThenResetPhase for the empty test of the taken flag). */

void Octopus_WaitLimitThenResetPhase(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        DEBUG_PRINT();
    }
    if (group->common.gate.duration <= (s32)actor->base.stateTimer)
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, OCTOPUS_ACTION_WAIT_HIDDEN);
    else
        actor->base.stateTimer++;
}

/* After the hit (Octopus_UpdateStagger): once the submerge is done, wait withdrawn. */
void Octopus_WithdrawWhenDone(struct ChaseActor *actor)
{
    SceneActorControl_TakeStateEntry(actor);
    if (actor->base.stepDone) {
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_WITHDRAWN, 0, OCTOPUS_WITHDRAWN_WAIT);
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, OCTOPUS_CONTROL_IDLE);
    }
}

struct RoomActor;

/* After the defeat: gone for good, without terrain collision. */
void Octopus_HideWithoutCollision(struct ChaseActor *actor)
{
    if (TakeReset(actor)) {
        ActorStatus_SetBodyBit(actor, 1);
        ResetState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY);
        SceneActorTerrain_DisableCollision(actor);
    }
    actor->base.stateTimer++;
}

/* enum OctopusBehavior */
static void *sOctopusBehaviorHandlers[] = {
    Octopus_WaitForHold,   Octopus_WaitThenThrow, Octopus_WaitThenSlam,
    Octopus_StayRetracted, Octopus_StayUntilIdle, Octopus_WatchForNearbyPlayer,
};
/* enum OctopusAction */
static void *sOctopusActionHandlers[] = {
    Octopus_SinkThenRest,       Octopus_WaitHiddenForTarget, Octopus_WaitForAdjacentTarget,
    Octopus_WaitThenResetPhase, Octopus_EmergeThenGrab,
};

void SceneActorControl_CountFlaggedFrames(struct ChaseActor *);
/* enum OctopusWithdrawnStep */
static void *sOctopusWithdrawnHandlers[] = {
    Octopus_WaitLimitThenResetPhase,
    SceneActorControl_CountFlaggedFrames,
    Octopus_HideWithoutCollision,
    Octopus_WithdrawWhenDone,
};

void Octopus_InstallStateTables(struct ChaseActor *actor)
{
    actor->base.actionCallbacks = sOctopusActionHandlers;
    actor->base.behaviorCallbacks = sOctopusBehaviorHandlers;
    actor->base.withdrawnCallbacks = sOctopusWithdrawnHandlers;
}

/* Damage taken (Ivy_OnDamage with other sounds): the hit control, unless motion flag 0x100
 * shields it, which only clears motion flag 0x20. */

void Octopus_UpdateStagger(struct ChaseActor *, s32);

s32 Octopus_OnDamage(struct ChaseActor *actor)
{
    u16 suppressed;
    u32 value;
    s32 result;
    u32 mask;
    if (actor->base.reactionSoundVariant == 0)
        Sound_PlaySong(0x211);
    else
        Sound_PlaySong(0x13E);
    mask = 0x100;
    value = actor->base.motionFlags;
    suppressed = mask & value;
    if (!suppressed) {
        SceneActorChase_SetState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
        SceneActorChase_SetControl(actor, Octopus_UpdateStagger, OCTOPUS_CONTROL_HIT_RECOIL);
        result = 1;
    } else {
        u32 mask = ~0x20;
        mask &= value;
        actor->base.motionFlags = mask;
        result = 0;
    }
    return result;
}

s32 SceneActorProfiles_FindOrAdd(u32, u32);

void Octopus_InitProfileId(struct ChaseActor *actor)
{
    actor->base.profileId = SceneActorProfiles_FindOrAdd(actor->base.category, 0);
}

/* Placement: clear the capture state, move the actor from its cell's corner to its center
 * (0x20 on x and z), copy the position to the sprite and show the standing pose. */

void Octopus_ResetPlacement(struct ChaseActor *actor)
{
    struct Octopus *context = actor->base.context;
    context->captureFlags = 0;
    context->targetMissFrames = 0;
    actor->base.body.position.x += 0x20;
    actor->base.body.position.z += 0x20;
    if (!actor->base.drawableKind) {
        struct DisplaySequenceSprite *sprite = actor->base.drawable;
        sprite->position = actor->base.body.position;
    } else {
        struct SceneActorRegistryTileDrawable *sprite = actor->base.drawable;
        sprite->position = actor->base.body.position;
    }
    SceneActorAnimation_SelectDirectionalEntry((void *)actor, OCTOPUS_ANIM_STAND);
    {
        struct SceneActorControlMotionDrawable *drawable = actor->base.drawable;
        DisplaySequence_StepState(drawable, &drawable->sequence);
    }
}

union SceneActorCollisionVector {
    struct ContactPackedVector vector;
    u32 words[2];
};

void SceneActorCollision_InitBodyWithFlags(struct ChaseActor *, void *, void *, void (*)(void),
                                           void *, u32);

void SceneActorCollision_InitAttack(struct ChaseActor *, void *, void *, void (*)(void), u32,
                                    void *);

void Octopus_OnBodyContact(void *, void *, void *);

void Octopus_OnAttackContact(void);

/* Body collider 64 x 256 x 64 centered on the cell (flags 0x5005), and an empty attack
 * collider (Octopus_DisableAttackCollider keeps it out of tests). */
void Octopus_InitColliders(struct ChaseActor *actor)
{
    union SceneActorCollisionVector bounds, offset, attackBounds, attackOffset;
    bounds.vector.x = 64;
    bounds.vector.y = 256;
    bounds.vector.z = 64;
    offset.words[0] = 0x800000;
    offset.vector.z = 0;
    SceneActorCollision_InitBodyWithFlags(actor, &bounds, &offset, Octopus_OnBodyContact, actor,
                                          0x5005);
    attackBounds.words[0] = 0;
    attackBounds.vector.z = 0;
    attackOffset.words[0] = 0;
    attackOffset.vector.z = 0;
    SceneActorCollision_InitAttack(actor, &attackBounds, &attackOffset, Octopus_OnAttackContact, 1,
                                   actor);
}

void Octopus_ReturnToRoutePoint(struct ChaseActor *actor);

void SceneActorTerrain_ResumeDrawable(struct ChaseActor *);

/* Script command 9: after 60 frames, Octopus_ReturnToRoutePoint. */
void Octopus_BeginReturnToRoutePoint(struct ChaseActor *actor)
{
    SceneActorChase_SelectState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
    SceneActorChase_ResetStateEntry(actor);
    SceneActorDelay_Configure(&actor->group.response, Octopus_ReturnToRoutePoint, 3, 0, 0, 60);
    SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAlternateAfterDelay,
                               OCTOPUS_CONTROL_DELAY);
    SceneActorTerrain_ResumeDrawable(actor);
    ActorStatus_SetBodyBit(actor, 1);
}

/* Start sunk in the cell, waiting hidden. */
void Octopus_BeginIdleAnimation(struct ChaseActor *actor)
{
    SceneActorAnimation_SelectDirectionalFlags(actor, OCTOPUS_ANIM_SUBMERGE);
    ActorStatus_SetBodyBit(actor, 1);
    SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, OCTOPUS_ACTION_WAIT_HIDDEN);
    SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, OCTOPUS_CONTROL_IDLE);
}

/* The target handle starts twelve bytes before the player's position. */

union ScenePlayerSlot {
    struct Player *player;
    struct SceneActorChasePlayer *tracking;
};

static inline void SubtractPosition(s16 *delta, const struct ContactPosition *from,
                                    const struct ContactPosition *to)
{
    delta[0] = from->x - to->x;
    delta[1] = from->y - to->y;
    delta[2] = from->z - to->z;
}

/* gPlayers under a second name: read through gPlayers, the slot-0 load shares the address with
 * the loop's and the unit no longer matches. */
extern u8 *gUnknown_02000580[];

/* The nearest player within twice the tracking limit (0x24000 squared units while player
 * status 0x10000 is set), skipping players with status 0x1000; none while the Octopus grabs
 * and status 0x40000 is set. Only slot 0 is scanned (docs/BUGS.md D35). */
void *Octopus_FindNearbyPlayer(struct ChaseActor *actor)
{
    void *result = 0;
    s32 limit = actor->base.tracking.limit * 2;

    s16 delta[4];
    union ScenePlayerSlot *players;
    struct ContactPosition *position;
    s32 count;
    u32 excluded;
    s16 *difference;
    struct Player *initial = (struct Player *)gUnknown_02000580[0];
    u32 mask = 0x10000;
    if (initial->statusFlags & mask) {
        limit = 0x24000;
    }
    if ((actor->base.controlKind == OCTOPUS_CONTROL_GRAB) && (initial->statusFlags & 0x40000)) {
        return 0;
    }
    excluded = 0x1000;
    difference = delta;
    position = &actor->base.body.position;
    players = (union ScenePlayerSlot *)gPlayers;
    for (count = 0; count >= 0; count--) {
        if (players->player && !(players->player->statusFlags & excluded)) {
            s32 distance;
            SubtractPosition(difference, &players->player->body.position, position);
            distance = difference[0] * difference[0] + difference[2] * difference[2];
            if (limit > distance) {
                limit = distance;
                result = &players->tracking->target;
            }
        }
        players++;
    }
    return result;
}

/* What a target reference points at: an actor's block at +0x50 (position at +0x5C), or the
 * player record Octopus_FindNearbyPlayer returns. */

struct ChaseActor *SceneActorRegistry_FindNearestCategoryActor(const struct ContactPosition *);

static inline struct SceneActorBody *KeepTarget(struct ChaseActor *actor, struct SceneActorBody *target)
{
    actor->base.tracking.target = (void *)target;
    return target;
}

/* The nearer of Octopus_FindNearbyPlayer's player and the nearest category actor on the same
 * height within the tracking limit, if it stands on a cell next to the Octopus (mode 1: any
 * side, turning to face it; otherwise the side it faces). Kept as tracking.target. */

struct SceneActorBody *Octopus_FindAdjacentTarget(struct ChaseActor *actor, s32 mode)
{
    s32 best = actor->base.tracking.limit;
    struct ChaseActor *other;
    struct SceneActorBody *target = Octopus_FindNearbyPlayer(actor);
    struct ContactPosition delta;
    u32 cell;
    if (target && actor->base.body.position.y == target->position.y) {
        s32 distance;
        MovementCurve_SubtractPositions(&delta, &actor->base.body.position, &target->position);
        distance = delta.x * delta.x + delta.z * delta.z;
        if (best > distance)
            best = distance;
        else
            target = 0;
    }
    other = SceneActorRegistry_FindNearestCategoryActor(&actor->base.body.position);
    if (other && actor->base.body.position.y == other->base.body.position.y) {
        MovementCurve_SubtractPositions(&delta, &actor->base.body.position,
                                        &other->base.body.position);
        if (best > (delta.x * delta.x + delta.z * delta.z))
            target = &other->base.body;
    }
    if (!target)
        return 0;
    cell = CellIndex(&target->position);
    if (mode == 1) {
        if (actor->base.terrainCell + 1 == cell) {
            actor->base.body.direction = 0;
            return KeepTarget(actor, target);
        }
        if (actor->base.terrainCell - 1 == cell) {
            actor->base.body.direction = 0x80;
            return KeepTarget(actor, target);
        }
        if (actor->base.terrainCell + MAP_WIDTH == cell) {
            actor->base.body.direction = 0x40;
            return KeepTarget(actor, target);
        }
        if (actor->base.terrainCell - MAP_WIDTH == cell) {
            actor->base.body.direction = 0xC0;
            return KeepTarget(actor, target);
        }
    } else {
        switch (((actor->base.body.direction + 0x20) >> 6) & 3) {
            case 0:
                if (actor->base.terrainCell + 1 == cell)
                    return KeepTarget(actor, target);
                break;
            case 1:
                if (actor->base.terrainCell + MAP_WIDTH == cell)
                    return KeepTarget(actor, target);
                break;
            case 2:
                if (actor->base.terrainCell - 1 == cell)
                    return KeepTarget(actor, target);
                break;
            case 3:
                if (actor->base.terrainCell - MAP_WIDTH == cell)
                    return KeepTarget(actor, target);
                break;
        }
    }
    return 0;
}

/* The held player's pose for the hold frame: frames 0-2 as they are, 3 is 1, 4 is 0. */
u32 Octopus_GetHeldPose(struct ChaseActor *actor)
{
    struct SceneActorControlMotionDrawable *drawable = actor->base.drawable;
    struct DisplaySequenceState *sequence = &drawable->sequence;
    if (sequence->index == 3)
        return 1;
    if (sequence->index == 4)
        return 0;
    return sequence->index;
}

s32 Callback_InvokeActor(void *, void *);

void SceneActorControl_DispatchControl(void *);

s32 Octopus_DisableAttackCollider(struct ChaseActor *actor);

s32 Octopus_UpdateBodyColliderPosition(struct ChaseActor *actor);

s32 Octopus_Update(struct ChaseActor *actor)
{
    Octopus_DisableAttackCollider(actor);
    Callback_InvokeActor(actor, actor->base.stateCallbacks[actor->base.state]);
    SceneActorControl_DispatchControl(actor);
    Octopus_UpdateBodyColliderPosition(actor);
    return 1;
}

void SceneActor_UpdateActiveCallbacks(void *);

s32 Octopus_UpdateCallbacks(void *actor)
{
    SceneActor_UpdateActiveCallbacks(actor);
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

u32 Octopus_Destroy(struct ChaseActor *actor)
{
    u8 *drawable = actor->base.drawable;

    if (actor->base.drawableKind == 0)
        Sprite_Remove(drawable);
    else
        Anim_Remove(&((struct SceneActorAnimationTileDrawable *)drawable)->tile);
    Heap_Free(drawable);
    if (MonsterInit_TestMotionFlags(actor, 0x100))
        SceneMessages_UnregisterReceiver(actor->base.receiver);
    if (*actor->base.shadow == 1)
        Shadow_Destroy(actor->base.shadow);
    if (!SceneActorPlacement_ReadFlags32(&actor->base, 0x2000000))
        TerrainOverlay_QueueRemoveActor(&actor->base.body);
    SceneBody_Unregister(&actor->base.body);
    Collider_Remove(&actor->base.colliderA);
    SceneActorRegistry_UnlinkActor(actor);
    return 0;
}

void Octopus_InitProfileId(struct ChaseActor *actor);

s32 Octopus_Update(struct ChaseActor *actor);

void Octopus_UpdateDefeat(struct ChaseActor *actor, s32 frame);

s32 Octopus_OnDamage(struct ChaseActor *actor);

void Octopus_ResetPlacement(struct ChaseActor *actor);

void Octopus_InitColliders(struct ChaseActor *actor);

void Octopus_InstallStateTables(struct ChaseActor *actor);

void Octopus_BeginIdleAnimation(struct ChaseActor *actor);

s32 Octopus_UpdateCallbacks(void *);

u32 Octopus_Destroy(struct ChaseActor *s);

void SceneActorControl_RestoreInactiveDefaults(struct ChaseActor *);
void SceneActorPlacement_HideActor(void *, s32);
void SceneActorPlacement_ShowActor(struct ChaseActor *, s32);
void SceneActorPlacement_ResumeResetControl(struct RoomActor *);
void SceneActorScript_ApplyRouteStartCommand(struct ChaseActor *, const u16 *);
void SceneActorScript_ApplyTargetResetCommand(struct ChaseActor *, const u8 *);
static void (*sOctopusScriptCommands[])() = {
    SceneActorControl_RestoreInactiveDefaults,
    SceneActorPlacement_HideActor,
    SceneActorPlacement_ShowActor,
    SceneActorPlacement_ResumeResetControl,
    SceneActorScript_ApplyRouteStartCommand,
    SceneActorScript_ApplyTargetResetCommand,
    NULL,
    NULL,
    NULL,
    Octopus_BeginReturnToRoutePoint,
};

void Memory_Clear(void *dst, s32 bytes); /* zero fill (bytes, then CpuSet words) */

u32 SceneActorReaction_OnEnemyDefault(void);

u8 SceneActorTarget_UpdateTrackedContact(void *);

void SceneActorReaction_ResolvePlacementDamage(void);

void SceneActorPlacement_ResetStateThree(void);

void SceneActorReaction_BeginTargetRecovery(void);

void SceneActorScript_OnCommand(void *actor, const u16 *command);

void SceneActorMovement_ResolveRoutePosition(void *);

void SceneActorBehavior_InitializeShadow(void *);

u32 Route_GetCurrentPointFacing(void *);

void SceneActorPlacement_HideActor(void *, s32);

void SceneActorAnimation_SelectDirectionalEntry(struct RoomActor *, s32);

void SceneActorBehavior_InstallCallbackTables(void *);

void SceneActorTerrain_ReadScriptParameters(void *);

void *Heap_Alloc(s32 size); /* first-fit allocation from gHeapHead; NULL on failure */

void SceneActorRegistry_SetObjectContext(void *, void *, s32, s32);

void AnimData_SelectPaletteBank(void *, s32);

s32 Anim_Step(void *, void *);

u8 SceneActorRegistry_LinkActor(void *);

static inline void OctopusInit_DrawablePosition(struct ChaseActor *actor)
{
    if (actor->base.drawableKind == 0)
        ((struct DisplaySequenceSprite *)actor->base.drawable)->position = actor->base.body.position;
    else
        ((struct SceneActorRegistryTileDrawable *)actor->base.drawable)->position =
            actor->base.body.position;
}

static inline void OctopusInit_InitializeBody(void *object, u32 *fill)
{
    struct ChaseActor *actor = object;
    struct SceneActorChaseGroup *group = &actor->group;
    struct SceneActorBody *body = &actor->base.body;
    struct ContactPosition origin;
    s32 mode, secondLimit, firstLimit, gateDuration, variant;
    u16 scriptParameter;
    struct SceneActorRegistryRoute *route;
    actor->base.behaviorFlags = 0;
    actor->base.statusFlags = 0;
    actor->base.enabled = 0;
    actor->base.bounceTenths = 8;
    actor->base.placementFlags = Script_GetKeywordValue('M', 0);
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
    scriptParameter = (u16)Script_GetKeywordValue('F', 0);
    actor->base.findScript = scriptParameter;
    scriptParameter = (u16)Script_GetKeywordValue('R', 0);
    actor->base.scriptId = scriptParameter;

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
    actor->base.hudKind = Script_GetKeywordValue('K', 2);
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
        OctopusInit_DrawablePosition(actor);
        actor->base.body.direction = Route_GetCurrentPointFacing(route);
    }

    if (MonsterInit_TestMotionFlags(actor, 0x200))
        TargetRegistry_RegisterActor(&group->common.motionTarget, body,
                                     SceneActorReaction_SetMotionMode);
    SceneBody_SetSprite(body, MonsterInit_GetDrawableKind(actor) == 0 ? actor->base.drawable : 0);
    if (MonsterInit_GetCategory(actor) == MONSTER_CATEGORY_DOG)
        SceneBody_SetMovementProbe(body, actor->base.movementProbe, 0x3C, 0x3C);
    else
        SceneBody_SetMovementProbe(body, actor->base.movementProbe, 0x40, 0x40);

    group->common.bodyId = actor->base.body.id;
    group->common.bodyPosition = &actor->base.body.position;
}

static inline void OctopusInit_InstallCompletionCallbacks(struct ChaseActor *actor)
{
    actor->base.onMessage = SceneActorScript_OnCommand;
    actor->base.update = (SceneActorResultCallback)Octopus_UpdateCallbacks;
    actor->base.destroy = (SceneActorResultCallback)Octopus_Destroy;
}

static inline void OctopusInit_InstallRoutes(struct ChaseActor *actor)
{
    actor->base.routeReset = Octopus_ResetPlacement;
    MonsterInit_WriteDataPointer(&actor->base.commandTable.opaque, sOctopusScriptCommands);
}

static inline void OctopusInit_ResetCapture(void *object)
{
    struct Octopus *octopus = object;
    octopus->captureFlags = 0;
}

/* Script keywords: 'M' placement flags, 'N' body mode, 'l' health limits and the withdrawn
 * wait (Octopus_WaitLimitThenResetPhase), 'A' health and stats, 'X' experience, 'K'/'V' HUD,
 * 'b'/'H'/'L'/'E' status flags, 'F'/'R' scripts, 'S' start hidden, 'P' the grab: miss limit,
 * squeeze interval and escape presses. */

s32 Octopus_Init(void *object)
{
    struct Octopus *octopus = object;
    struct ChaseActor *actor = object;
    struct SceneActorChaseGroup *group = &octopus->chase.group;
    // concession-ok(const-local): Both CpuSet fills read the same fixed source word.
    u32 zero;
    struct ContactPosition widgetOrigin;
    u32 flag;

    OctopusInit_ResetCapture(octopus);
    SceneActorRegistry_SetObjectContext(actor, actor, 0, 1);
    MonsterInit_SetCategory(actor, MONSTER_CATEGORY_OCTOPUS);
    Octopus_InitProfileId(actor);
    if (MonsterInit_GetDrawableKind(actor) == 0) {
        u8 *heap;
        actor->base.drawable = Heap_Alloc(0x5C);
        Memory_Clear(actor->base.drawable, 0x5C);
        heap = MonsterInit_Drawable(actor);
        MonsterInit_InitializeSprite(heap, 0xD291, 0xDCEB);
        if (MonsterInit_GetCategory(actor) == MONSTER_CATEGORY_LUN ||
            MonsterInit_GetCategory(actor) == MONSTER_CATEGORY_GHOST)
            heap[7] = 1; /* sprite.priority (struct SceneActorAnimationSequenceDrawable) */
        actor->base.body.direction = 0;
    } else {
        u8 *heap;
        actor->base.drawable = Heap_Alloc(0x80);
        Memory_Clear(actor->base.drawable, 0x80);
        heap = MonsterInit_Drawable(actor);
        MonsterInit_ClearPosition(&zero, &widgetOrigin);
        MonsterInit_InitializeWidget(heap, 0xCB05, 0xD291, &widgetOrigin);
        actor->base.animationIndex = 0xFF;
    }
    OctopusInit_InitializeBody(actor, &zero);
    if (Script_SeekToKeyword('P')) {
        octopus->targetMissLimit = MonsterInit_ReadHalfword(0);
        octopus->interval = MonsterInit_ReadByte(0);
        octopus->escapePresses = MonsterInit_ReadByte(0);
    }
    actor->base.body.position.x += 0x20;
    actor->base.body.position.z += 0x20;
    OctopusInit_DrawablePosition(actor);
    MonsterInit_ReadPalette(actor, 0x248, 0x192);
    Octopus_InitColliders(actor);
    MonsterInit_InstallSequenceCallbacks(actor, Octopus_Update, 0, 0, 0, 0, 0, 0,
                                         Octopus_UpdateDefeat, SceneActorReaction_OnEnemyDefault, 0,
                                         0, SceneActorReaction_ResolvePlacementDamage,
                                         Octopus_OnDamage);
    MonsterInit_InitializeGroup(group, 0, 0, 0, 0, 0, 0, 1);
    OctopusInit_InstallRoutes(actor);
    MonsterInit_SetBehaviorFlags(actor, 0x200);
    MonsterInit_SetStatusFlags(actor, 0x408);
    MonsterInit_SetMotionFlags(actor, 0x40);
    if (Script_GetKeywordValue('E', 0))
        MonsterInit_SetStatusFlags(actor, 0x2000000);
    SceneActorTerrain_ReadScriptParameters(actor);
    flag = 0;
    if (MonsterInit_TestMotionFlags(actor, 4)) {
        MonsterInit_SetStatusFlags(actor, 0x2000);
        flag = 1;
    }
    if (flag != 1) {
        MonsterInit_SetState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, OCTOPUS_ACTION_SINK);
        SceneActorChase_SetControl(actor, MonsterInit_GetStandingControl(actor), 0);
    }
    MonsterInit_InitializeRegion(actor);
    if (MonsterInit_TestMotionFlags(actor, 0x40))
        MonsterInit_MaskColliderFlags(&actor->base.colliderA, ~0x100);
    if (Script_GetKeywordValue('S', 0) != 0 || !MonsterInit_IsInCurrentRegion(actor))
        SceneActorPlacement_HideActor(actor, 0);
    SceneActorAnimation_SelectDirectionalEntry(&actor->base, OCTOPUS_ANIM_STAND);
    if (actor->base.drawableKind == 0)
        DisplaySequence_Step(actor->base.drawable);
    else
        Anim_Step(&((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile,
                  actor->base.drawable);
    MonsterInit_ClearReceiver(actor);
    SceneActorBehavior_InstallCallbackTables(actor);
    Octopus_InstallStateTables(actor);
    Octopus_BeginIdleAnimation(actor);
    MonsterInit_SaveControl(MonsterInit_SavedControlOf(actor), actor);
    OctopusInit_InstallCompletionCallbacks(actor);
    if (!SceneActorRegistry_LinkActor(actor))
        return -1;
    return 0;
}

s32 Octopus_Init(void *object);

void Octopus_Create(void)
{
    struct Octopus *octopus = Heap_Alloc(sizeof(struct Octopus));
    if (octopus != 0) {
        Memory_Clear(octopus, sizeof(struct Octopus));
        if (Octopus_Init(octopus) < 0) {
            Octopus_Destroy(&octopus->chase);
            Heap_Free(octopus);
        }
    }
}
