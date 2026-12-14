#include "monsters/sword/sword_task.h"
#include "player/defeat_rewards.h"
#include "scene/actor/scene_actor_placement.h"
#include "system/game_state/game_state_flags.h"
#include "scene/motion/contact_position_motion.h"
#include "scene/actor/scene_actor_record.h"
#include "scene/actor/scene_actor_defeats.h"
#include "scene/terrain/terrain_collision.h"
#include "player/target_registry/target_registration.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "global.h"
#include "scene/actor/scene_actor_reset.h"
#include "monsters/ivy/ivy_phase.h"
#include "monsters/ivy/ivy.h"
#include "engine/math/math_shift.h"
#include "monsters/ivy/phase_object.h"
#include "engine/word_flags.h"
#include "scene/actor/scene_actor_reaction.h"
#include "engine/engine.h"
#include "engine/math/scene_vec.h"
#include "engine/video/display_sequence_inline.h"
#include "scene/motion/scene_actor_chase_reaction.h"
#include "scene/motion/scene_actor_terrain.h"
#include "gba/macro.h"
#include "gba/syscall.h"
#include "player/player.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "system/game_state/game_state.h"
#include "scene/actor/scene_actor_behavior.h"
#include "script/script_utility.h"
#include "engine/runtime.h"
#include "scene/actor/scene_actor_defeat_effects.h"
#include "debug.h"
#include "scene/motion/scene_actor_chase.h"
#include "scene/actor/scene_actor_control_motion.h"
#include "npc/manager/scene_actor_animation.h"
#include "scene/actor/scene_actor_registry.h"
#include "scene/actor/scene_actor_state.h"
#include "scene/actor/scene_actor_drawable_flags.h"
#include "scene/collision/scene_body_api.h"
#include "scene/actor/scene_actor_init_dispatch.h"
#include "monsters/scene_actor_init_group.h"
#include "engine/video/render.h"
#include "engine/engine_globals.h"
#include "monsters/scene_actor_init_primitives.h"
#include "monsters/scene_actor_init_graphics.h"
#include "scene/actor/scene_actor_init_actor.h"
#include "engine/math/movement_curve.h"

/* With drawableKind 0 (the Ivy's case) the drawable is a SceneActorAnimationSequenceDrawable;
 * its sprite priority (0 front .. 3 back) changes as the vine rises and sinks. */

void SceneActorBehavior_ApplyContactReaction(void *, void *, void *);

static inline u8 Ivy_TestCaptureFlags(struct Ivy *context, u32 flags)
{
    if (context->captureFlags & flags)
        return 1;
    return 0;
}

void Ivy_OnPrimaryContact(void *source, void *target, struct ChaseActor *actor)
{
    if (SceneActorPlacement_IsUnavailable(&actor->base))
        return;
    if (Ivy_TestCaptureFlags(actor->base.context, IVY_CAPTURE_RELEASED))
        return;
    SceneActorBehavior_ApplyContactReaction(source, target, actor);
}

void Ivy_OnSecondaryContact(void)
{
}

void SceneActorAnimation_SelectDirectionalFlags(struct RoomActor *, s32);

static inline void Ivy_Hide(struct ChaseActor *actor)
{
    actor->base.colliderA.flags |= CONTACT_COLLIDER_DISABLED;
    actor->base.colliderA.flags &= ~CONTACT_COLLIDER_HIDDEN;
    SceneActorPlacement_SetFlags(ROOM_ACTOR_PLACEMENT_HIDDEN, &actor->base);
}

void Ivy_UpdateActiveState(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        ((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sprite.priority = 2;
        actor->base.colliderA.flags &= ~CONTACT_COLLIDER_DISABLED;
        actor->base.colliderA.flags |= CONTACT_COLLIDER_HIDDEN;
        HalfwordFlags_Clear(&actor->base.placementFlags, ROOM_ACTOR_PLACEMENT_HIDDEN);
    }
    SceneActorAnimation_SelectDirectionalFlags(&actor->base, IVY_ANIM_ACTIVE);
}

void Sound_PlaySong(u32);

void Ivy_Rise(struct ChaseActor *actor)
{
    if (SceneActorReaction_TakePrepared(actor)) {
        ((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sprite.priority = 2;
        actor->base.colliderA.responseValue = 0;
        ActorStatus_SetBodyBit(actor, 0);
        SceneActorAnimation_SelectDirectionalFlags(actor, IVY_ANIM_RISE);
        Sound_PlaySong(475);
    }
    if (actor->base.restart)
        actor->base.stepDone = 1;
}

/* No caller or table in the tree reaches the next two (Ivy_Sink plays the sinking animation). */

void Ivy_UpdateInactiveState(void)
{
}

void Ivy_Sink(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        ((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sprite.priority = 3;
        Ivy_Hide(actor);
        SceneActorAnimation_SelectDirectionalFlags(&actor->base, IVY_ANIM_SINK);
    }
}

struct Player;

s32 Player_BeginPositionRequest(struct Player *, struct ContactPosition *, struct ContactPosition *,
                                s32, s32, s32, s32, s32, u32);

void SceneActorReaction_ApplyHitResponse(void *, u32, struct ContactPosition *, u32, u32, u32);

struct SceneActorBody *Ivy_FindAdjacentTarget(struct ChaseActor *, s32);

void Ivy_UpdateHold(struct ChaseActor *actor, s32 frame);

void Ivy_RetractAfterGrab(struct ChaseActor *actor);

struct IvyOffset {
    u16 x, y, z, pad;
};

static struct IvyOffset sIvyGrabOffsets[2][5] = {{{0x52, 0xFA},
                                                  {0x70, 0x10E, 0xFFFB},
                                                  {0x76, 0x10E, 0xFFFB},
                                                  {0x76, 0x10E, 0xFFFB},
                                                  {0x5C, 0x104, 0xFFFB}},
                                                 {{0xFFE8, 0xFA, 0x52},
                                                  {0xFFEC, 0x10E, 0x6A},
                                                  {0xFFEC, 0x10E, 0x6A},
                                                  {0xFFEC, 0x10E, 0x6A},
                                                  {0xFFEC, 0x10E, 0x6A}}};

static inline void Ivy_Facing(struct ChaseActor *actor, u8 *quadrant, u8 *flip)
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

static inline void Ivy_SuspendBodyCollider(struct ContactCollider *collider)
{
    collider->flags |= CONTACT_COLLIDER_DISABLED;
    collider->flags &= ~CONTACT_COLLIDER_HIDDEN;
}

static inline s32 Ivy_GetElapsed(struct DisplaySequenceState *sequence)
{
    return sequence->elapsed;
}

static inline void Ivy_ResumeContact(struct ChaseActor *actor)
{
    struct ContactCollider *body = &actor->base.colliderA;
    body->flags &= ~CONTACT_COLLIDER_DISABLED;
    body->flags |= CONTACT_COLLIDER_HIDDEN;
    HalfwordFlags_Clear(&actor->base.placementFlags, ROOM_ACTOR_PLACEMENT_HIDDEN);
}

struct IvyFrameIndex {
    u16 index;
};

static inline struct IvyFrameIndex Ivy_ReadFrame(struct DisplaySequenceState *sequence)
{
    struct IvyFrameIndex value = {0};
    value.index = sequence->index;
    return value;
}

void Ivy_UpdateGrabAttack(struct ChaseActor *actor)
{
    struct DisplaySequenceState *anim =
        &((struct SceneActorControlMotionDrawable *)actor->base.drawable)->sequence;
    struct SceneActorBody *target;
    struct ContactPosition pos;
    u8 quadrant, flip;

    if (SceneActorReaction_TakePrepared(actor))
        SceneActorAnimation_SelectDirectionalEntry((void *)actor, IVY_ANIM_GRAB);
    if (anim->index == 3 && anim->elapsed == 0)
        Sound_PlaySong(0x1DD);

    if (Ivy_ReadFrame(anim).index == 3 && Ivy_GetElapsed(anim) > 6) {
        Ivy_Hide(actor);
        if (Ivy_FindAdjacentTarget(actor, 0)) {
            SceneActorChase_SetControl(actor, Ivy_UpdateHold, IVY_CONTROL_HOLD);
            SceneActorChase_SetState(actor, SCENE_ACTOR_STATE_ACTIVE, 2, IVY_BEHAVIOR_HOLD);

            Ivy_Facing(actor, &quadrant, &flip);
            pos.x = actor->base.body.position.x + sIvyGrabOffsets[flip][anim->index].x;
            pos.y = actor->base.body.position.y + sIvyGrabOffsets[flip][anim->index].y;
            pos.z = actor->base.body.position.z + sIvyGrabOffsets[flip][anim->index].z;
            target = (void *)actor->base.tracking.target;
            if (target->mode <= 3) {
                Player_BeginPositionRequest(gPlayers[target->mode], (void *)&pos, 0, 0, flip, 0, 0,
                                            0, 0);
            } else if (target->mode == 4) {
                struct ChaseActor *victim = target->owner;
                victim->base.colliderA.responseValue = 0;
                SceneActorTerrain_ClearCollisionTimers((void *)victim);
                HalfwordFlags_Clear(&victim->base.motionFlags, 0x20);
                SceneActorReaction_ApplyHitResponse(victim, 0, &pos, 0, flip, 0);
            }
            {
                struct Ivy *context = actor->base.context;
                u32 mask = IVY_CAPTURE_HOLDS_PLAYER;
                context->captureFlags |= mask;
            }
            return;
        }
    } else if (anim->index <= 1) {
        Ivy_ResumeContact(actor);
    } else {
        Ivy_SuspendBodyCollider(&actor->base.colliderA);
        SceneActorPlacement_SetFlags(ROOM_ACTOR_PLACEMENT_HIDDEN, &actor->base);
    }

    if (actor->base.restart) {
        Ivy_ResumeContact(actor);
        SceneActorChase_SetControl(actor, Ivy_RetractAfterGrab, IVY_CONTROL_RETRACT);
        SceneActorChase_SetState(actor, SCENE_ACTOR_STATE_ACTIVE, 2, IVY_BEHAVIOR_RELEASED);
    }
}

void Ivy_UpdateActiveState(struct ChaseActor *actor);

void Ivy_RetractAfterGrab(struct ChaseActor *actor)
{
    if (SceneActorReaction_TakePrepared(actor)) {
        actor->base.colliderA.flags &= ~CONTACT_COLLIDER_DISABLED;
        actor->base.colliderA.flags |= CONTACT_COLLIDER_HIDDEN;
        HalfwordFlags_Clear(&actor->base.placementFlags, ROOM_ACTOR_PLACEMENT_HIDDEN);
        SceneActorAnimation_SelectDirectionalEntry((void *)actor, IVY_ANIM_RETRACT);
    }
    if (actor->base.restart) {
        SceneActorChase_SetControl(actor, Ivy_UpdateActiveState, IVY_CONTROL_ACTIVE);
        SceneActorChase_SetBehavior(actor, IVY_ACTION_COOL_DOWN);
    }
}

s32 Div(s32, s32);

s32 Mod(s32, s32);

u8 *TerrainModifiers_FindCellOverride(s32, s32);

s32 Player_ApplyPositionRequest(struct Player *, struct ContactPosition *, s32, u32, s32, s32, s32,
                                u32);

void SceneHud_SetTimedState(u32, s32, u32, u32, u32, u32);

void DamageNumberDisplay_Show(void *, u32, s32, void *, void *, u32);

u32 Ivy_GetAnimationStatus(struct ChaseActor *);

static inline void CellCenter(struct ContactPosition *out, u32 cell)
{
    s32 x = Mod(cell, *(s16 *)(gTerrainMap->cells + 4));
    s32 z = Div(cell, *(s16 *)(gTerrainMap->cells + 4));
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

static inline void ClearHeld(struct Ivy *context)
{
    u32 *flags = &context->captureFlags;
    u32 mask = ~2;
    *flags &= mask;
}

static inline u8 PlayerIsDown(struct Player *player)
{
    if (player->life == 0)
        return 1;
    return 0;
}

static inline void ReportDrain(struct ChaseActor *victim)
{
    struct ContactPackedVector range;
    if (SceneActorDamage_ShouldShow(victim)) {
        s32 health = victim->base.health;
        u32 max = (u16)victim->base.defaultHealth;
        s32 kind = (s16)victim->base.hudKind;
        s32 parameter = (s16)victim->base.hudLabel;
        SceneHud_SetTimedState(victim->base.body.id, health, max, kind, 0, parameter);
        ZeroFill8(&range);
        if (victim->base.reactionSoundVariant || !(victim->base.hitAttributes & 0x20000))
            DamageNumberDisplay_Show(&victim->base.colliderA, victim->base.reactionSoundVariant, 0,
                                     &victim->base.body.position, &range, 1);
    }
}

/* Ivy hold (tentative): keeps the held actor or player at the vine's per-frame offset
 * (sIvyGrabOffsets, mirrored for the left-facing quadrants). A held actor (target kind 4) is
 * drained after 140 frames (HUD update, damage number) and handed back with its control
 * callback at group+0x22C; a held player (kind <= 3) is released onto the center of the
 * actor's cell once its hold time runs out or it stops struggling, otherwise kept in place.
 */

/* D-pad presses the player has made since the hold began (the counter wraps at 256). */
static inline s32 Ivy_PressesSinceGrab(struct Ivy *context)
{
    s32 start = context->startPresses;
    s32 now = gPlayers[0]->facingChangeEffects;

    if (now < start) {
        s32 wrapped = start - 256;
        return now - wrapped;
    }
    return now - start;
}

void Ivy_UpdateHold(struct ChaseActor *actor, s32 frame)
{
    struct Ivy *context = actor->base.context;
    struct SceneActorChaseGroup *group = &actor->group;
    struct DisplaySequenceState *sequence =
        &((struct SceneActorControlMotionDrawable *)actor->base.drawable)->sequence;
    struct SceneActorBody *target;
    u8 quadrant, flip;
    struct ContactPosition position __attribute__((aligned(4)));
    s32 index;

    if (SceneActorReaction_TakePrepared(actor)) {
        context->startPresses = gPlayers[0]->facingChangeEffects;
        Ivy_Hide(actor);
    }
    target = (void *)actor->base.tracking.target;
    Ivy_Facing(actor, &quadrant, &flip);
    if (target->mode <= 3) {
        /* A held player is placed for the frame about to be shown. */
        if (sequence->elapsed + 1 >= sequence->duration) {
            index = sequence->index + 1;
            if (index >= sequence->frameCount)
                index = 0;
        } else {
            index = sequence->index;
        }
    } else {
        index = sequence->index;
    }
    position.x = actor->base.body.position.x + sIvyGrabOffsets[flip][index].x;
    position.y = actor->base.body.position.y + sIvyGrabOffsets[flip][index].y;
    position.z = actor->base.body.position.z + sIvyGrabOffsets[flip][index].z;
    if (target->mode == 4) {
        struct ChaseActor *victim;
        ((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sprite.priority = 2;
        victim = target->owner;
        SceneActorReaction_ApplyHitResponse(victim, 0, (void *)&position, 0, flip, 0);
        if (frame > 0x8C) {
            s32 health = victim->base.health;
            victim->base.colliderA.cost = health;
            victim->base.reactionSoundVariant = health;
            victim->base.health = 0;
            ReportDrain(victim);
            SceneActorTerrain_EnterState(victim, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
            SceneActorChase_SetControl(victim, group->defeatBurstControl, 0x1E);
            ClearHeld(context);
            actor->base.stepDone = 1;
            return;
        }
    } else if (target->mode <= 3) {
        struct Player *player;
        ((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sprite.priority = 1;
        player = target->owner;
        if (Mod(frame, context->interval) == 0) {
            u32 status, power, flags;

            if (PlayerIsDown(player) || Ivy_PressesSinceGrab(context) > context->escapePresses) {
                quadrant = Math_ShiftTowardZero((actor->base.body.direction + 0x20) & 0xFF, 6) << 6;
                CellCenter(&position, actor->base.terrainCell);
                Player_ApplyPositionRequest(player, &position, 0x40, quadrant, 0x3C, 0, 0, 0);
                ClearHeld(context);
                SceneActorChase_SetBehavior(actor, IVY_ACTION_COOL_DOWN);
                SceneActorChase_SetControl(actor, Ivy_UpdateActiveState, IVY_CONTROL_ACTIVE);
                return;
            }
            status = Ivy_GetAnimationStatus(actor);
            power = actor->base.attacks.first[1];
            flags = actor->base.attacks.flags[1];
            Player_BeginPositionRequest(player, &position, 0, status, flip, 0, 0, power, flags);
        } else {
            Player_BeginPositionRequest(player, &position, 0, Ivy_GetAnimationStatus(actor), flip,
                                        0, 0, 0, 0);
        }
    }
    SceneActorAnimation_SelectDirectionalFlags((void *)actor, IVY_ANIM_HOLD);
    if (sequence->index == 0 && sequence->elapsed == 0)
        Sound_PlaySong(0x1DE);
    if (frame > 0xB4)
        actor->base.stepDone = 1;
}

/* Ivy release start (tentative): on entry disables the main collider, plays directional
 * animation 0x15 and puts a held player back on the center of the actor's terrain cell; then
 * clears context flag 2. */

void Ivy_BeginRelease(struct ChaseActor *actor)
{
    struct Ivy *context = actor->base.context;

    if (SceneActorReaction_TakePrepared(actor)) {
        struct SceneActorBody *target;
        struct ContactPosition position;
        u8 angle;

        Ivy_Hide(actor);
        SceneActorAnimation_SelectDirectionalEntry((void *)actor, IVY_ANIM_RELEASE);
        target = (void *)actor->base.tracking.target;
        CellCenter(&position, actor->base.terrainCell);
        angle = Math_ShiftTowardZero((actor->base.body.direction + 0x20) & 0xFF, 6) << 6;
        if (target->mode <= 3)
            Player_ApplyPositionRequest(target->owner, &position, 0x40, angle, 0x3C, 0, 0, 0);
        ((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sprite.priority = 2;
        ClearHeld(context);
    }
    if (actor->base.restart)
        actor->base.stepDone = 1;
}

void Ivy_UpdateHitRecoil(struct ChaseActor *actor, s32 frame)
{
    struct DisplaySequenceState *animation =
        &((struct SceneActorControlMotionDrawable *)actor->base.drawable)->sequence;

    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        SceneActorAnimation_SelectDirectionalFlags(&actor->base, IVY_ANIM_HIT);
        actor->base.restart = 0;
        Ivy_Hide(actor);
        HalfwordFlags_Set(0x20, &actor->base.motionFlags);
    }
    HalfwordFlags_Set(0x10, &actor->base.reactionFlags);
    if (frame <= 17 && animation->index == 0) {
        u16 elapsed = animation->elapsed;
        u16 firstTick = animation->duration ? 1 : 0;
        if (elapsed == firstTick && animation->duration != 1)
            animation->elapsed = 0;
    }
    if (actor->base.restart) {
        actor->base.stepDone = 0;
        SceneActorChase_ClearMotionFlagComponent(actor, 0x20);
        SceneActorChase_ClearWordFlags(&actor->base.behaviorFlags, 0x80);
        SceneActorChase_SetControl(actor, Ivy_UpdateActiveState, IVY_CONTROL_ACTIVE);
        SceneActorChase_SetBehavior(actor, IVY_ACTION_WAIT_FOR_TARGET);
        actor->base.body.direction = actor->base.tracking.heading;
    }
}

void Ivy_Wither(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered))
        SceneActorAnimation_SelectDirectionalFlags(&actor->base, IVY_ANIM_WITHER);
    if (actor->base.restart) {
        ActorStatus_SetDrawableFlags(actor, 1);
        actor->base.stepDone = 1;
    }
}

s32 Bestiary_GetEntryForActor(u32, s32);
void Bestiary_UnlockEntry(u32);
void SceneActorBehavior_CallDropScript(struct RoomActor *actor);
void SceneActorPlacement_PlayCategoryEventSound(struct ChaseActor *actor);
struct Projectile;
struct Projectile *SpriteProjectile_Create(struct ContactPosition *position,
                                           struct ContactPosition *velocity, u32 resource,
                                           u32 script, u32 sequence, u32 lifetime, u32 flags,
                                           u32 colliderFlags, s32 palette, u32 flip, u32 speed,
                                           s32 colliderKind, s32 sizeX, s32 sizeY, s32 sizeZ);
void Ivy_Rise(struct ChaseActor *actor);

/* Bit of the hit reaction mask that prevents Ivy from reviving. */
enum { IVY_HIT_FINAL_DEFEAT = 0x10 };

static inline void Ivy_Revive(struct ChaseActor *actor)
{
    s32 health = actor->base.defaultHealth;
    if (health <= 0)
        health = 0;
    actor->base.health = health;
    SceneActorChase_ClearMotionFlagComponent(actor, 0x40);
    SceneActorChase_SetBehavior(actor, IVY_ACTION_RISE);
    SceneActorChase_SetControl(actor, Ivy_Rise, IVY_CONTROL_RISE);
    {
        struct ContactCollider *collider = &actor->base.colliderA;
        collider->flags |= CONTACT_COLLIDER_HIDDEN;
        ContactCollider_ClearFlags(collider, CONTACT_COLLIDER_DISABLED);
    }
    HalfwordFlags_Clear(&actor->base.placementFlags, ROOM_ACTOR_PLACEMENT_HIDDEN);
}

/* The vine can run a one-shot retreat script (d) before reviving.
 * Recheck the hit after twenty frames. Only a final defeat grants
 * experience and advances the saved counters. */
void Ivy_UpdateDefeat(struct ChaseActor *actor, s32 frame)
{
    struct Ivy *context = actor->base.context;
    u32 *drawable = actor->base.drawable;

    if (SceneActorReaction_TakePrepared(actor)) {
        struct ContactPosition velocity;
        s32 id;
        struct ScriptUtilityArguments arguments;

        SceneActorChase_SetMotionFlags(actor, 0x40);
        SceneActorAnimation_SelectDirectionFlagsVariant(&actor->base, IVY_ANIM_DEFEAT, 1);
        Ivy_SuspendBodyCollider(&actor->base.colliderA);
        SceneActorPlacement_SetFlags(ROOM_ACTOR_PLACEMENT_HIDDEN, &actor->base);
        SceneActorPlacement_PlayCategoryEventSound(actor);
        ZeroFill8(&velocity);
        ContactPosition_SetPolarOffset(&velocity, actor->base.reactionDirection,
                                       Random_NextSample() & 0x1F);
        velocity.y = (Random_NextSample() & 0x1F) + 0x30;
        SpriteProjectile_Create(&actor->base.body.position, &velocity, 0xD638, 0x99DD, 10, 0x1E, 2,
                                0, 0x12A, 0, 0, 0, 0, 0, 0);
        if (actor->base.hitReactionFlags & IVY_HIT_FINAL_DEFEAT)
            Sound_PlaySong(0xE5);
        else if (context->retreatScript) {
            id = actor->base.body.id;
            arguments.count = 1;
            arguments.values = &id;
            Script_Call(context->retreatScript, &arguments);
            context->retreatScript = 0;
        }
    }
    if (frame <= 20)
        return;
    if (!(actor->base.hitReactionFlags & IVY_HIT_FINAL_DEFEAT)) {
        Ivy_Revive(actor);
        return;
    }
    if (GameState_TestWorldFlags(0x400)) {
        Sound_PlaySong(0xE5);
        SceneActorChase_SetReactionFlags(actor, 0x1000);
    } else {
        SceneActorEffects_PlayDefeatBurst(actor);
    }
    *drawable |= 1;
    SceneActorBehavior_CallDropScript(&actor->base);
    SceneActor_RunDefeatScript(actor);
    if (!SceneActorChase_MotionFlags(actor, 0x4000) && (u32)(actor->base.category - 11) > 2)
        Bestiary_UnlockEntry(
            Bestiary_GetEntryForActor(actor->base.category, actor->base.paletteOffset));
    SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
    SceneActorChase_SetTypedState(actor, 1, 0, 2);
    SceneActor_RecordDefeatCounts(&actor->base);
    Player_AddExperience(actor->base.experience);
    Player_RefreshLifeState(actor->base.hitAttributes, actor->base.fieldA1);
    SceneActorRecord_RecordDefeat(actor);
}

s32 Ivy_SetAuxiliaryColliderFlag(struct ChaseActor *actor)
{
    ContactCollider_SetFlags(&actor->base.colliderB, CONTACT_COLLIDER_DISABLED);
    return 1;
}

void Collider_SetPosition(void *, void *, u32);

s32 Ivy_UpdateColliderPosition(struct ChaseActor *actor)
{
    Collider_SetPosition(&actor->base.colliderA, &actor->base.body.position, 0);
    return 1;
}

void Ivy_UpdateGrabAttack(struct ChaseActor *actor);

void Ivy_WaitForAdjacentTarget(struct ChaseActor *actor)
{
    struct Ivy *state = actor->base.context;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        ContactCollider_ClearFlags(&actor->base.colliderA, CONTACT_COLLIDER_DISABLED);
        ContactCollider_SetFlags(&actor->base.colliderA, CONTACT_COLLIDER_HIDDEN);
        HalfwordFlags_Clear(&actor->base.placementFlags, ROOM_ACTOR_PLACEMENT_HIDDEN);
    }
    if (!Ivy_FindAdjacentTarget(actor, 1))
        state->targetMissFrames++;
    else
        state->targetMissFrames = 0;
    if ((s32)actor->base.stateTimer > 30 && state->targetMissFrames == 0) {
        SceneActorChase_SetState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
        SceneActorChase_SetControl(actor, Ivy_UpdateGrabAttack, IVY_CONTROL_GRAB);
    }
    actor->base.stateTimer++;
}

void Ivy_RiseFromHiding(struct ChaseActor *actor)
{
    struct Ivy *state = actor->base.context;

    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        SceneActorChase_SetControl(actor, Ivy_Rise, IVY_CONTROL_RISE);
        state->targetMissFrames = 0;
    }
    if (actor->base.stepDone) {
        ContactCollider_ClearFlags(&actor->base.colliderA, CONTACT_COLLIDER_DISABLED);
        ContactCollider_SetFlags(&actor->base.colliderA, CONTACT_COLLIDER_HIDDEN);
        HalfwordFlags_Clear(&actor->base.placementFlags, ROOM_ACTOR_PLACEMENT_HIDDEN);
        SceneActorChase_SetControl(actor, Ivy_UpdateActiveState, IVY_CONTROL_ACTIVE);
        SceneActorChase_SetBehavior(actor, IVY_ACTION_COOL_DOWN);
    }
    actor->base.stateTimer++;
}

/* Arm the vine's hold: Ivy_UpdateHold takes over with state 0x25. The
   arguments, the early address and the local constants give the ROM's
   instruction order: agbcc emits code in source evaluation order. */

void Ivy_WaitForHold(struct ChaseActor *actor)
{
    SceneActorControl_TakeStateEntry(actor);
    if (actor->base.stepDone) {
        SceneActorChase_SetControl(actor, Ivy_UpdateHold, IVY_CONTROL_HOLD);
        SceneActorChase_SetPhase(actor, 2, IVY_BEHAVIOR_HOLD);
    } else
        actor->base.stateTimer++;
}

void Ivy_StayReleased(struct ChaseActor *actor)
{
    if (actor->base.stateEntered)
        actor->base.stateEntered = 0;
}

/* Count frames; after 30, restart the phase (the count still advances).
   The empty test of the taken flag is what the sibling Ivy_WaitLimitThenResetPhase needs
   too: without it cse carries values across and reload picks other
   registers. */

void Ivy_WaitThenResetPhase(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        DEBUG_PRINT();
    }
    if ((s32)actor->base.stateTimer > 30)
        Ivy_ResetPhase((u8 *)actor);
    actor->base.stateTimer++;
}

void Ivy_BeginRelease(struct ChaseActor *actor);

void Ivy_WaitThenBeginRelease(struct ChaseActor *actor)
{
    SceneActorControl_TakeStateEntry(actor);
    if (actor->base.stepDone) {
        SceneActorChase_SetControl(actor, Ivy_BeginRelease, IVY_CONTROL_RELEASE);
        SceneActorChase_SetPhase(actor, 2, IVY_BEHAVIOR_RELEASE);
    }
}

void Ivy_WaitThenResumeActive(struct ChaseActor *actor)
{
    SceneActorControl_TakeStateEntry(actor);
    if (actor->base.stepDone) {
        SceneActorChase_SetControl(actor, Ivy_UpdateActiveState, IVY_CONTROL_ACTIVE);
        SceneActorChase_SetPhase(actor, 0, IVY_ACTION_COOL_DOWN);
    }
}

/* Count frames until the limit at sub + 0x42, then restart the phase.
   Testing the taken flag (even with an empty body) ends cse's extended
   block there, so cse does not carry `sub` across it: the ROM keeps sub in
   a register instead of folding sub + 0x42 into p + 0x416. */

void Ivy_WaitLimitThenResetPhase(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        DEBUG_PRINT();
    }
    if (group->common.gate.duration <= (s32)actor->base.stateTimer)
        Ivy_ResetPhase((u8 *)actor);
    else
        actor->base.stateTimer++;
}

void SceneActorTerrain_DisableCollision(void *);

void Ivy_HideAfterDefeat(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        ActorStatus_SetDrawableFlags(actor, 1);
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
        SceneActorTerrain_DisableCollision(actor);
    }
    actor->base.stateTimer++;
}

void Ivy_Wither(struct ChaseActor *actor);

void Ivy_UpdateWithering(struct ChaseActor *actor)
{
    if (Chase_TakeArrived(actor))
        SceneActorChase_SetControl(actor, Ivy_Wither, IVY_CONTROL_WITHER);
    if (actor->base.stepDone) {
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0x10);
        SceneActorChase_SetState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
        SceneActorChase_SetReactionFlags(actor, 0x1000);
    }
}

static void *sIvyBehaviorHandlers[] = {
    Ivy_WaitForHold,
    Ivy_WaitThenBeginRelease,
    Ivy_WaitThenResumeActive,
    Ivy_StayReleased,
};
static void *sIvyActionHandlers[] = {
    Ivy_WaitForAdjacentTarget,
    Ivy_RiseFromHiding,
    Ivy_WaitThenResetPhase,
    Ivy_UpdateWithering,
};

void SceneActorControl_CountFlaggedFrames(struct ChaseActor *);
static void *sIvyWithdrawnHandlers[] = {
    Ivy_WaitLimitThenResetPhase,
    SceneActorControl_CountFlaggedFrames,
    Ivy_HideAfterDefeat,
};

void Ivy_InitControlPresets(struct ChaseActor *actor)
{
    actor->base.actionCallbacks = sIvyActionHandlers;
    actor->base.behaviorCallbacks = sIvyBehaviorHandlers;
    actor->base.withdrawnCallbacks = sIvyWithdrawnHandlers;
}

void Ivy_UpdateHitRecoil(struct ChaseActor *actor, s32 frame);

s32 Ivy_OnDamage(struct ChaseActor *actor)
{
    s32 started;

    if (actor->base.reactionSoundVariant == 0)
        Sound_PlaySong(0x211);
    else
        Sound_PlaySong(0x13E);
    if (!Chase_MotionFlags(actor, 0x100)) {
        SceneActorChase_SetState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
        SceneActorChase_SetControl(actor, Ivy_UpdateHitRecoil, IVY_CONTROL_HIT_RECOIL);
        started = 1;
    } else {
        SceneActorChase_ClearMotionFlagComponent(actor, 0x20);
        started = 0;
    }
    return started;
}

/* Ivy release (tentative): once per capture (context flag 1), and when context flag 2 says the
 * player is held, puts the player back on the center of the actor's terrain cell facing the
 * actor's quadrant (cue 0xE6); then returns the actor to idle with both colliders disabled. */

void Ivy_ReleaseCapturedPlayer(struct ChaseActor *actor)
{
    if (Ivy_TestCaptureFlags(actor->base.context, IVY_CAPTURE_RELEASED))
        return;
    if (Ivy_TestCaptureFlags(actor->base.context, IVY_CAPTURE_HOLDS_PLAYER)) {
        struct SceneActorBody *target;
        struct ContactPosition position;
        s32 angle;

        CellCenter(&position, actor->base.terrainCell);
        angle = Math_ShiftTowardZero((actor->base.body.direction + 0x20) & 0xFF, 6) << 6;
        target = (void *)actor->base.tracking.target;
        if (target->mode <= 3) {
            Player_ApplyPositionRequest(target->owner, &position, 0x40, angle, 0x3C, 0, 0, 0);
            Sound_PlaySong(0xE6);
        }
        ((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sprite.priority = 2;
    }
    SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
    SceneActorChase_SetBehavior(actor, IVY_ACTION_WITHER);
    ContactCollider_SetFlags(&actor->base.colliderA, 4);
    ContactCollider_SetFlags(&actor->base.colliderB, CONTACT_COLLIDER_DISABLED);
    HalfwordFlags_Set(0x800, &actor->base.placementFlags);
    ((struct Ivy *)actor->base.context)->captureFlags |= IVY_CAPTURE_RELEASED;
    actor->base.health = 0;
}

void SceneActorRegistry_SendToCategory(s32, s16 *);

void Ivy_NotifyGroup(void)
{
    s16 msg = 6;
    SceneActorRegistry_SendToCategory(0x18, &msg);
}

s32 SceneActorProfiles_FindOrAdd(u32, u32);

void Ivy_InitProfileId(struct ChaseActor *actor)
{
    actor->base.profileId = SceneActorProfiles_FindOrAdd(actor->base.category, 0);
}

/* Ivy drawable reset (tentative): clears the context's capture flags, moves the actor by 0x20
 * on x and z, copies the position to the drawable, selects directional entry 0 and steps the
 * display sequence. */

void Ivy_ResetPlacement(struct ChaseActor *actor)
{
    struct Ivy *context = actor->base.context;
    struct SceneActorControlMotionDrawable *drawable;

    context->captureFlags = 0;
    context->targetMissFrames = 0;
    actor->base.body.position.x += 0x20;
    actor->base.body.position.z += 0x20;
    if (!actor->base.drawableKind)
        ((struct DisplaySequenceSprite *)actor->base.drawable)->position =
            actor->base.body.position;
    else
        ((struct SceneActorRegistryTileDrawable *)actor->base.drawable)->position =
            actor->base.body.position;
    SceneActorAnimation_SelectDirectionalEntry((void *)actor, IVY_ANIM_STAND);
    drawable = actor->base.drawable;
    DisplaySequence_StepState(drawable, &drawable->sequence);
}

void Ivy_OnPrimaryContact(void *source, void *target, struct ChaseActor *actor);

void Ivy_OnSecondaryContact(void);

void SceneActorCollision_InitBodyWithFlags(struct ChaseActor *, void *, void *, void (*)(void),
                                           struct ChaseActor *, u32);

void SceneActorCollision_InitAttack(struct ChaseActor *, void *, void *, void (*)(void), u32,
                                    struct ChaseActor *);

void Ivy_InitializeContactColliders(struct ChaseActor *actor)
{
    union SceneActorRegistryPackedPosition bodySize, bodyOffset, attackSize, attackOffset;
    bodySize.packed.x = 0x40;
    bodySize.packed.y = 0x7f;
    bodySize.packed.z = 0x40;
    bodyOffset.packed.x = 0;
    bodyOffset.packed.y = 0x80;
    bodyOffset.packed.z = 0;
    SceneActorCollision_InitBodyWithFlags(actor, &bodySize, &bodyOffset, Ivy_OnPrimaryContact,
                                          actor, 0x5005);
    attackSize.packed.x = 0;
    attackSize.packed.y = 0;
    attackSize.packed.z = 0;
    attackOffset.packed.x = 0;
    attackOffset.packed.y = 0;
    attackOffset.packed.z = 0;
    SceneActorCollision_InitAttack(actor, &attackSize, &attackOffset, Ivy_OnSecondaryContact, 1,
                                   actor);
}

void Ivy_EnterActiveState(struct ChaseActor *actor)
{
    SceneActorTerrain_EnterState(actor, 0, 0, 0);
    SceneActorChase_SetControl(actor, Ivy_UpdateActiveState, IVY_CONTROL_ACTIVE);
}

void *Ivy_FindNearestPlayer(struct ChaseActor *actor)
{
    void *target = 0;
    s32 limit = actor->base.tracking.limit * 2;
    struct ContactPosition difference;
    struct Player **slot;
    s32 i;
    u32 flags;
    {
        /* gPlayers[0] through its address: written as gPlayers[0] the literal pool differs. */
        struct Player *player = ((struct Player **)0x02000580)[0];
        u32 mask = 0x10000;
        flags = player->statusFlags;
        if (mask & flags) {
            limit = 0x24000;
        }
    }
    if ((actor->base.controlKind == 3) && (flags & 0x40000)) {
        return 0;
    }
    {
        u32 blocked = 0x1000;
        struct ContactPosition *delta = &difference;
        const struct ContactPosition *origin = &actor->base.body.position;
        slot = gPlayers;
        for (i = 0; i >= 0; i--) {
            struct Player *player = *slot;
            if (player && !(player->statusFlags & blocked) && player->positionResetValue == 0) {
                s32 distance;
                const struct ContactPosition *position = &player->body.position;
                delta->x = position->x - origin->x;
                delta->y = position->y - origin->y;
                delta->z = position->z - origin->z;
                distance = delta->x * delta->x + delta->z * delta->z;
                if (limit > distance) {
                    limit = distance;
                    target = &((struct SceneActorChasePlayer *)*slot)->target;
                }
            }
            slot++;
        }
    }
    return target;
}

/* What a target reference points at: an actor's block at +0x50 (position at +0x5C), or the
 * player record Ivy_FindNearestPlayer returns. */

void *Ivy_FindNearestPlayer(struct ChaseActor *actor);

struct ChaseActor *SceneActorRegistry_FindNearestCategoryActor(const struct ContactPosition *);

static inline struct SceneActorBody *Ivy_BindAdjacentTarget(struct ChaseActor *actor,
                                                            struct SceneActorBody *target)
{
    actor->base.tracking.target = (void *)target;
    return target;
}

static inline u32 CellIndex(const struct ContactPosition *position)
{
    s32 x = position->x >> 8, z = position->z >> 8;
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        return 0;
    return gTerrainMap->rows[z] + x;
}

/* Ivy target search (tentative): the nearer of Ivy_FindNearestPlayer's candidate and the nearest
 * category actor on the same level within the distance limit; it must stand on the terrain
 * cell next to the actor (mode 1: any side, turning to face it; otherwise the side it faces).
 * Stores the result at +0xDC. */

struct SceneActorBody *Ivy_FindAdjacentTarget(struct ChaseActor *actor, s32 mode)
{
    s32 best = actor->base.tracking.limit;
    struct ChaseActor *other;
    struct SceneActorBody *target = Ivy_FindNearestPlayer(actor);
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
        s32 distance;
        MovementCurve_SubtractPositions(&delta, &actor->base.body.position,
                                        &other->base.body.position);
        distance = delta.x * delta.x + delta.z * delta.z;
        if (best > distance)
            target = &other->base.body;
    }
    if (!target)
        return 0;
    cell = CellIndex(&target->position);
    if (mode == 1) {
        if (actor->base.terrainCell + 1 == cell) {
            actor->base.body.direction = 0;
            return Ivy_BindAdjacentTarget(actor, target);
        }
        if (actor->base.terrainCell - 1 == cell) {
            actor->base.body.direction = 0x80;
            return Ivy_BindAdjacentTarget(actor, target);
        }
        if (actor->base.terrainCell + ((const struct TerrainGrid *)gTerrainMap->cells)->width ==
            cell) {
            actor->base.body.direction = 0x40;
            return Ivy_BindAdjacentTarget(actor, target);
        }
        if (actor->base.terrainCell - ((const struct TerrainGrid *)gTerrainMap->cells)->width ==
            cell) {
            actor->base.body.direction = 0xC0;
            return Ivy_BindAdjacentTarget(actor, target);
        }
    } else {
        switch (((actor->base.body.direction + 0x20) >> 6) & 3) {
            case 0:
                if (actor->base.terrainCell + 1 == cell)
                    return Ivy_BindAdjacentTarget(actor, target);
                break;
            case 1:
                if (actor->base.terrainCell +
                        ((const struct TerrainGrid *)gTerrainMap->cells)->width ==
                    cell)
                    return Ivy_BindAdjacentTarget(actor, target);
                break;
            case 2:
                if (actor->base.terrainCell - 1 == cell)
                    return Ivy_BindAdjacentTarget(actor, target);
                break;
            case 3:
                if (actor->base.terrainCell -
                        ((const struct TerrainGrid *)gTerrainMap->cells)->width ==
                    cell)
                    return Ivy_BindAdjacentTarget(actor, target);
                break;
        }
    }
    return 0;
}

u32 Ivy_GetAnimationStatus(struct ChaseActor *actor)
{
    struct DisplaySequenceState *sequence =
        &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence;
    if (sequence->index == 3)
        return 1;
    if (sequence->index == 4)
        return 0;
    return sequence->index;
}

s32 Callback_InvokeActor(void *, void *);

void SceneActorControl_DispatchControl(void *);

s32 Ivy_SetAuxiliaryColliderFlag(struct ChaseActor *actor);

s32 Ivy_UpdateColliderPosition(struct ChaseActor *actor);

s32 Ivy_Update(struct ChaseActor *actor)
{
    Ivy_SetAuxiliaryColliderFlag(actor);
    Callback_InvokeActor(actor, actor->base.stateCallbacks[actor->base.state]);
    SceneActorControl_DispatchControl(actor);
    Ivy_UpdateColliderPosition(actor);
    return 1;
}

void SceneActor_UpdateActiveCallbacks(void *);

s32 Ivy_UpdateInteraction(void *actor)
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

u32 Ivy_Destroy(struct ChaseActor *actor)
{
    u8 *drawable = actor->base.drawable;

    if (actor->base.drawableKind == 0)
        Sprite_Remove(drawable);
    else
        Anim_Remove(drawable + 0x20);
    Heap_Free(drawable);
    if (MonsterInit_TestMotionFlags(actor, 0x100))
        SceneMessages_UnregisterReceiver(actor->base.receiver);
    if (actor->base.shadow[0] == 1)
        Shadow_Destroy(actor->base.shadow);
    if (!SceneActorPlacement_ReadFlags32(&actor->base, 0x2000000))
        TerrainOverlay_QueueRemoveActor(&actor->base.body);
    SceneBody_Unregister((u8 *)&actor->base.body);
    Collider_Remove(&actor->base.colliderA);
    SceneActorRegistry_UnlinkActor(actor);
    return 0;
}

void Ivy_InitProfileId(struct ChaseActor *actor);

s32 Ivy_Update(struct ChaseActor *actor);

void Ivy_UpdateDefeat(struct ChaseActor *actor, s32 frame);

s32 Ivy_OnDamage(struct ChaseActor *actor);

void Ivy_ResetPlacement(struct ChaseActor *actor);

void Ivy_InitializeContactColliders(struct ChaseActor *actor);

void Ivy_InitControlPresets(struct ChaseActor *actor);

void Ivy_EnterActiveState(struct ChaseActor *actor);

s32 Ivy_UpdateInteraction(void *);

u32 Ivy_Destroy(struct ChaseActor *actor);

void SceneActorControl_RestoreInactiveDefaults(struct ChaseActor *);
void SceneActorPlacement_HideActor(void *, s32);
void SceneActorPlacement_ShowActor(struct ChaseActor *, s32);
void SceneActorPlacement_ResumeResetControl(struct RoomActor *);
void SceneActorScript_ApplyRouteStartCommand(struct ChaseActor *, const u16 *);
void SceneActorScript_ApplyTargetResetCommand(struct ChaseActor *, const u8 *);
static void (*sIvyScriptCommands[])() = {
    SceneActorControl_RestoreInactiveDefaults,
    SceneActorPlacement_HideActor,
    SceneActorPlacement_ShowActor,
    SceneActorPlacement_ResumeResetControl,
    SceneActorScript_ApplyRouteStartCommand,
    SceneActorScript_ApplyTargetResetCommand,
    Ivy_ReleaseCapturedPlayer,
};

void Memory_Clear(void *dst, s32 bytes); /* zero fill (bytes, then CpuSet words) */

void SceneActorReaction_OnEnemyDefault(void);

void SceneActorReaction_ResolvePlacementDamage(void);

void SceneActorScript_OnCommand(void *actor, const u16 *command);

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

static inline void IvyInit_InitializeBody(void *object, u32 *fill)
{
    struct ChaseActor *actor = object;
    struct SceneActorChaseGroup *group = &actor->group;
    struct SceneActorBody *body = &actor->base.body;
    struct ContactPosition origin;
    s32 mode, firstLimit, secondLimit, gateDuration, statValue;
    u16 scriptParameter;
    struct SceneActorRegistryRoute *rt;
    actor->base.behaviorFlags = 0;
    actor->base.statusFlags = 0;
    actor->base.enabled = 0;
    actor->base.bounceTenths = 8;
    actor->base.placementFlags = Script_GetKeywordValue(0x4D, 0);
    actor->base.animationDurationScale = 0x40;
    MonsterInit_ClearPosition(fill, &origin);
    mode = Script_GetKeywordValue(0x4E, 0);

    MonsterInit_ReadAttacks(actor);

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
    MonsterInit_ReadTargeting(&actor->base.tracking);
    if (Script_GetKeywordValue(0x62, 0))
        MonsterInit_SetStatusFlags(actor, 0x200);
    scriptParameter = (u16)Script_GetKeywordValue(0x46, 0);
    actor->base.findScript = scriptParameter;
    scriptParameter = (u16)Script_GetKeywordValue(0x52, 0);
    actor->base.scriptId = scriptParameter;

    if (Script_SeekToKeyword(0x41)) {
        MonsterInit_SetInitialHealth(actor, MonsterInit_ReadHalfword(0));
        group->halfHealth = MonsterInit_Half(MonsterInit_GetInitialHealth(actor));
        actor->base.field9E = MonsterInit_ReadByte(0);
        actor->base.defense = MonsterInit_ReadByte(0);
        actor->base.contactReward = MonsterInit_ReadByte(0);
        actor->base.fieldA2 = MonsterInit_ReadHalfword(0);
        actor->base.fieldA4 = MonsterInit_ReadHalfword(0);
    }

    MonsterInit_InitializeHealth(actor, MonsterInit_GetInitialHealth(actor), firstLimit, secondLimit);

    if (Script_SeekToKeyword(0x58)) {
        actor->base.experience = MonsterInit_ReadWord(0);
        actor->base.fieldA1 = MonsterInit_ReadByte(0);
    }
    actor->base.hudKind = Script_GetKeywordValue(0x4B, 2);
    statValue = (s16)Script_GetKeywordValue(0x56, -1);
    if (statValue < 0)
        statValue = 0xFFFF;
    actor->base.hudLabel = statValue;
    if (Script_GetKeywordValue(0x48, 0))
        MonsterInit_SetStatusFlags(actor, 0x800);
    if (Script_GetKeywordValue(0x4C, 0))
        MonsterInit_SetStatusFlags(actor, 0x8000);

    SceneBody_Init(body, mode, &origin, 0, 4, actor);
    rt = &group->homeRoute;
    if (MonsterInit_ReadRoute(actor, group, rt)) {
        MonsterInit_SnapToRoute(&actor->base.body.position, rt);
        MonsterInit_DrawablePosition(actor);
        actor->base.body.direction = Route_GetCurrentPointFacing(rt);
    }

    if (MonsterInit_TestMotionFlags(actor, 0x200))
        TargetRegistry_RegisterActor(&group->common.motionTarget, body,
                                     SceneActorReaction_SetMotionMode);
    SceneBody_SetSprite(body, MonsterInit_GetDrawableKind(actor) == 0 ? actor->base.drawable : 0);
    if (MonsterInit_GetCategory(actor) == 0x15)
        SceneBody_SetMovementProbe(body, actor->base.movementProbe, 0x3C, 0x3C);
    else
        SceneBody_SetMovementProbe(body, actor->base.movementProbe, 0x40, 0x40);

    group->common.bodyId = actor->base.body.id;
    group->common.bodyPosition = &actor->base.body.position;
}

static inline void IvyInit_InstallCompletionCallbacks(struct ChaseActor *actor)
{
    actor->base.onMessage = SceneActorScript_OnCommand;
    actor->base.update = (SceneActorResultCallback)Ivy_UpdateInteraction;
    actor->base.destroy = (SceneActorResultCallback)Ivy_Destroy;
}

static inline void IvyInit_InstallRoutes(struct ChaseActor *actor)
{
    actor->base.routeReset = Ivy_ResetPlacement;
    MonsterInit_WriteDataPointer(&actor->base.commandTable.opaque, sIvyScriptCommands);
}

static inline void IvyInit_ResetCapture(void *object)
{
    struct ChaseActor *actor = object;
    ((struct Ivy *)actor)->captureFlags = 0;
}

static inline void IvyInit_EnableColliderContact(struct ContactCollider *collider)
{
    u32 flags = collider->flags;
    u32 mask = 8;
    mask |= flags;
    mask &= ~4;
    collider->flags = mask;
}

static inline void IvyInit_ClearMotionFlags(struct ChaseActor *actor, u32 mask)
{
    actor->base.placementFlags = mask & actor->base.placementFlags;
}

s32 Ivy_Init(void *object)
{
    struct Ivy *ivy = object;
    struct ChaseActor *actor = object;
    struct SceneActorChaseGroup *group = &ivy->chase.group;
    // concession-ok(const-local): Both CpuSet fills read the same fixed source word.
    u32 zero;
    struct ContactPosition origin;
    u32 startsHidden;

    IvyInit_ResetCapture(&ivy->chase);
    SceneActorRegistry_SetObjectContext(actor, actor, 0, 1);
    MonsterInit_SetCategory(actor, MONSTER_CATEGORY_IVY);
    Ivy_InitProfileId(actor);
    if (MonsterInit_GetDrawableKind(actor) == 0) {
        u8 *drawable;
        actor->base.drawable = Heap_Alloc(0x5C);
        Memory_Clear(actor->base.drawable, 0x5C);
        drawable = MonsterInit_Drawable(actor);
        MonsterInit_InitializeSprite(drawable, 0xD638, 0x99DD);
        if (MonsterInit_GetCategory(actor) == 0x11 || MonsterInit_GetCategory(actor) == 0x17)
            drawable[7] = 1;
        actor->base.body.direction = 0;
    } else {
        u8 *drawable;
        actor->base.drawable = Heap_Alloc(0x80);
        Memory_Clear(actor->base.drawable, 0x80);
        drawable = MonsterInit_Drawable(actor);
        MonsterInit_ClearPosition(&zero, &origin);
        MonsterInit_InitializeWidget(drawable, 0xCB05, 0xD638, &origin);
        actor->base.animationIndex = 0xFF;
    }
    IvyInit_InitializeBody(actor, &zero);
    if (Script_SeekToKeyword('P')) {
        ivy->unusedTargetMissLimit = MonsterInit_ReadHalfword(0);
        ivy->interval = MonsterInit_ReadByte(0);
        ivy->escapePresses = MonsterInit_ReadByte(0);
    }
    ivy->retreatScript = Script_GetKeywordValue('d', 0);
    actor->base.body.position.x += 0x20;
    actor->base.body.position.z += 0x20;
    MonsterInit_DrawablePosition(actor);
    MonsterInit_ReadPalette(actor, 0x12A, 0x192);
    Ivy_InitializeContactColliders(actor);
    MonsterInit_InstallOpaqueContactCallbacks(
        actor, Ivy_Update, 0, 0, 0, 0, 0, 0, Ivy_UpdateDefeat, SceneActorReaction_OnEnemyDefault, 0,
        0, SceneActorReaction_ResolvePlacementDamage, Ivy_OnDamage);
    MonsterInit_InitializeGroup(group, 0, 0, 0, 0, 0, 0, 1);
    IvyInit_InstallRoutes(actor);
    MonsterInit_SetBehaviorFlags(actor, 0x200);
    MonsterInit_SetStatusFlags(actor, 0x408);
    MonsterInit_SetMotionFlags(actor, 0xC0);
    if (Script_GetKeywordValue('E', 0))
        MonsterInit_SetStatusFlags(actor, 0x2000000);
    SceneActorTerrain_ReadScriptParameters(actor);
    startsHidden = 0;
    if (MonsterInit_TestMotionFlags(actor, 4)) {
        MonsterInit_SetStatusFlags(actor, 0x2000);
        startsHidden = 1;
    }
    if (startsHidden != 1) {
        MonsterInit_SetState(actor, 0, 0, 0);
        SceneActorChase_SetControl(actor, MonsterInit_GetStandingControl(actor), 0);
    }
    MonsterInit_InitializeRegion(actor);
    if (MonsterInit_TestMotionFlags(actor, 0x40))
        MonsterInit_MaskColliderFlags(&actor->base.colliderA, ~0x100);
    if (Script_GetKeywordValue('S', 0) || !MonsterInit_IsInCurrentRegion(actor))
        SceneActorPlacement_HideActor(actor, 0);
    SceneActorAnimation_SelectDirectionalEntry(actor, IVY_ANIM_STAND);
    if (actor->base.drawableKind == 0)
        DisplaySequence_Step(actor->base.drawable);
    else
        Anim_Step(actor->base.drawable + 0x20, actor->base.drawable);
    MonsterInit_ClearReceiver(actor);
    SceneActorBehavior_InstallCallbackTables(actor);
    Ivy_InitControlPresets(actor);
    Ivy_EnterActiveState(actor);
    if (MonsterInit_TestWorldFlags(0x400)) {
        SceneActorTerrain_EnterState(actor, 0, 0, 1);
        SceneActorChase_SetControl(actor, Ivy_Rise, IVY_CONTROL_RISE);
        IvyInit_EnableColliderContact(&actor->base.colliderA);
        IvyInit_ClearMotionFlags(actor, ~0x800);
    }
    MonsterInit_SaveControl(MonsterInit_SavedControlOf(actor), actor);
    IvyInit_InstallCompletionCallbacks(actor);
    if (!SceneActorRegistry_LinkActor(actor))
        return -1;
    return 0;
}

s32 Ivy_Init(void *object);

void Ivy_Create(void)
{
    u8 *p = Heap_Alloc(sizeof(struct Ivy));
    if (p != 0) {
        Memory_Clear(p, sizeof(struct Ivy));
        if (Ivy_Init(p) < 0) {
            Ivy_Destroy(p);
            Heap_Free(p);
        }
    }
}

s32 SceneActor_RampColorRed(struct PhaseObject *actor);

s32 Ivy_InitColorTransition(struct PhaseObject *p)
{
    p->green = (p->color >> 5) & 0x1f;
    p->blue = (p->color >> 10) & 0x1f;
    p->phaseUpdate = SceneActor_RampColorRed;
#ifdef UBFIX
    // falls off the end with r0 still p (the argument); Ivy_WaitForPrimaryActionCompletion tests the
    // low byte, so on hardware the first color step already counts as a completed pulse
    return (s32)p;
#endif
}

s32 SceneActor_RampColorRedHigh(struct PhaseObject *);

s32 SceneActor_RampColorRed(struct PhaseObject *actor)
{
    actor->red = Div(actor->pulseTimer << 4, actor->pulseDuration);
    if (actor->pulseTimer++ == actor->pulseDuration) {
        actor->phaseUpdate = SceneActor_RampColorRedHigh;
        actor->pulseTimer = 0;
    }
    actor->color = (actor->blue << 10) | (actor->green << 5) | actor->red;
    return 0;
}

s32 Ivy_UpdateRedBrightening(struct PhaseObject *p);

s32 SceneActor_RampColorRedHigh(struct PhaseObject *actor)
{
    actor->red = Div(actor->pulseTimer << 3, actor->pulseDuration) + 0x10;
    if (actor->pulseTimer++ == actor->pulseDuration) {
        actor->phaseUpdate = Ivy_UpdateRedBrightening;
        actor->pulseTimer = 0;
    }
    actor->color = (actor->blue << 10) | (actor->green << 5) | actor->red;
    return 0;
}

static inline u16 color(struct PhaseObject *p)
{
    return ((u32)p->blue << 10) | ((u32)p->green << 5) | (u32)p->red;
}

s32 SceneActor_LowerColorRedPeak(struct PhaseObject *actor);

s32 Ivy_WaitForColorRelease(struct PhaseObject *s);

s32 Ivy_UpdateRedBrightening(struct PhaseObject *p)
{
    p->red = Div(p->pulseTimer * 7, p->pulseDuration) + 24;
    if (p->pulseTimer++ == p->pulseDuration) {
        if (p->pulseMode == 0)
            p->phaseUpdate = SceneActor_LowerColorRedPeak;
        else
            p->phaseUpdate = Ivy_WaitForColorRelease;
        p->pulseTimer = p->pulseDuration;
    }
    p->color = (p->blue << 10) | (p->green << 5) | p->red;
    return 0;
}

s32 ColorPulse_FadeRed(struct PhaseObject *p);

s32 SceneActor_LowerColorRedPeak(struct PhaseObject *actor)
{
    actor->red = Div(actor->pulseTimer * 7, actor->pulseDuration) + 24;
    if (--actor->pulseTimer == -1) {
        actor->phaseUpdate = ColorPulse_FadeRed;
        actor->pulseTimer = actor->pulseDuration;
    }
    actor->color = (actor->blue << 10) | (actor->green << 5) | actor->red;
    return 0;
}

s32 ColorPulse_FinishRedFade(struct PhaseObject *p);

s32 ColorPulse_FadeRed(struct PhaseObject *p)
{
    p->red = Div(p->pulseTimer * 8, p->pulseDuration) + 16;
    if (--p->pulseTimer == -1) {
        p->phaseUpdate = ColorPulse_FinishRedFade;
        p->pulseTimer = p->pulseDuration;
    }
    p->color = (p->blue << 10) | (p->green << 5) | p->red;
    return 0;
}

s32 Ivy_InitColorTransition(struct PhaseObject *p);

s32 ColorPulse_FinishRedFade(struct PhaseObject *p)
{
    s32 finished;
    p->red = Div(p->pulseTimer * 16, p->pulseDuration);
    if (--p->pulseTimer != -1) {
        p->color = (p->blue << 10) | (p->green << 5) | p->red;
        finished = 0;
    } else {
        p->phaseUpdate = Ivy_InitColorTransition;
        p->pulseTimer = 0;
        p->color = (p->blue << 10) | (p->green << 5) | p->red;
        finished = 1;
    }
    return finished;
}

s32 Ivy_WaitForColorRelease(struct PhaseObject *s)
{
    s32 r;
    if (s->pulseMode)
        r = 1;
    else {
        s->phaseUpdate = SceneActor_LowerColorRedPeak;
        r = 0;
    }
    return r;
}

/* Split the RGB555 color at 0xD32 into its 5-bit channels at 0xCC4..0xCC6.
   The original is declared to return a value but has no return statement:
   r0 stays live to the end, so the argument is copied out of it and the
   epilogue pops into r1. */

u32 ColorPulse_UnpackColor(struct PhaseObject *p)
{
    p->red = p->color & 0x1F;
    p->green = (p->color >> 5) & 0x1F;
    p->blue = (p->color >> 10) & 0x1F;
}

static s32 sArmorPrimaryColliderOffsets[] = {-200, -60, 40};

// scope shape 2 (differences once low registers are set aside)

// confidence=low: places the primary collider at the actor position offset by a table value.

void Armor_PlacePrimaryCollider(struct PhaseObject *actor)
{
    struct ContactPackedVector position;
    s32 slot = Mod(actor->frame, 3);
    const s16 *x = &actor->position.x;
    const s32 *table = sArmorPrimaryColliderOffsets;
    const s32 *radius = table + slot;

    position.x = *x + *radius;
    position.y = actor->target->position.y + 220;
    position.z = actor->position.z + *radius;
    Collider_SetPosition(&actor->colliderB, &position, 0);
}

// confidence=low: trigonometric offsets position the main and four paired part colliders.

extern s16 gSineTable[];

static s32 sArmorOrbitColliderRadii[] = {40, 120, 180};

s32 Collider_Refresh(void *);

void Armor_UpdateOrbitingColliders(struct PhaseObject *actor)
{
    struct ContactPackedVector position;
    const s32 *radius;
    s32 i;
    s32 slot;
    s32 cosine;
    const s32 *table;
    actor->orbitAngle = 28 - actor->rotation;
    slot = Mod(actor->frame, 3);
    cosine = gSineTable[(actor->orbitAngle + 64) & 255];
    table = sArmorOrbitColliderRadii;
    radius = table + slot;
    position.x = ((cosine * *radius) >> 12) + actor->position.x;
    position.y = actor->target->position.y + 220;
    position.z = ((*radius * gSineTable[actor->orbitAngle]) >> 12) + actor->position.z;
    Collider_SetPosition(&actor->colliderA, &position, 0);
    Collider_SetPosition(&actor->colliderB, &position, 0);
    if (!(actor->colliderA.flags & 4))
        Collider_Refresh(&actor->colliderA);
    for (i = 0; i <= 3; i++) {
        const s32 *loopRadius;
        u8 *angle = &actor->orbitAngle;
        const s16 *trig = gSineTable;
        u16 *point;
        loopRadius = &table[slot];
        point = (void *)&position;
        point[0] =
            actor->entries[i].presentation.x + Div(trig[(*angle + 64) & 255] * *loopRadius, 4096);
        point[1] = actor->target->position.y + 220;
        point[2] = actor->entries[i].presentation.z + Div(trig[*angle] * *loopRadius, 4096);
        Collider_SetPosition(&actor->memberCollidersB[i], &position, 0);
        if (!(actor->memberCollidersA[i].flags & 4)) {
            Collider_Refresh(&actor->memberCollidersA[i]);
            Collider_SetPosition(&actor->memberCollidersA[i], &position, 0);
        }
    }
}

/* Ivy_UpdatePartColliders: same as Armor_UpdatePartColliders but the scene comes from the owner at +0x160 (provisional name) */

struct ArmorPart {
    u8 pad0[0x1C];
    s16 x, y, z;
    u8 pad22[0x26];
    u8 collider48[6];
    u16 flags4E;
    u8 pad50[0x4C];
    u8 collider9C[0xC4];
    struct {
        u8 pad[0x60];
        struct ArmorSceneUpdatePartColliders_080F2260 *scene;
    } *owner;
};

struct ArmorSceneUpdatePartColliders_080F2260 {
    u8 pad0[0x32];
    s16 height;
};

void Ivy_UpdatePartColliders(struct ArmorPart *p)
{
    struct ContactPosition position;
    struct ContactPosition delta;
    delta.y = p->owner->scene->height + 220 - p->y;
    delta.x = delta.z = (delta.y * 724) >> 10;
    position.x = p->x + delta.x;
    position.y = p->y + delta.y;
    position.z = p->z + delta.z;
    Collider_SetPosition(p->collider9C, &position, 0);
    Collider_SetPosition(p->collider48, &position, 0);
    if (!(p->flags4E & 4))
        Collider_Refresh(p->collider48);
}

void Ivy_OnDestroy(void)
{
}

#define ColorPulse_UpdateHitFlash Sword_UpdateBodyPaletteRestore

void Sword_UpdateBodyPaletteRestore(void);

void Collision_CalculateDamageResponse(void *, void *);

void PlayerStats_AddContactHundredths(void *, void *, s32);

void ColorPulse_ApplyContact(struct ContactCollider *a, struct ContactCollider *b,
                             struct PhaseObject *p)
{
    if (p->update == Sword_UpdateDefeatBurst)
        return;
    if (p->colliderB.responseValue) {
        if (p->damageKind) {
            b->cost = 0;
            b->costFlags = 0;
        }
    } else {
        Collision_CalculateDamageResponse(a, b);
        b->responseValue = a->responseValue;
        if (!p->hitUpdate) {
            if (b->cost || (a->reactionFlags & 0x40)) {
                u32 source = a->statRewardFlags;
                p->hitResponseD60 = source;
                p->hitResponseD64 = a->reactionFlags;
                p->hitResponseD68 = a->contactFlags;
                p->flashTimer = 8;
                p->hitUpdate = (void *)Sword_UpdateBodyPaletteRestore;
                AnimData_SelectPaletteBank(p->damageAnimation, p->damagePalette);
                PlayerStats_AddContactHundredths(a, b, p->contactReward);
            }
        }
        if (b->cost)
            Sound_PlaySong(318);
        else
            Sound_PlaySong(400);
        {
            u16 *velocity = (u16 *)&p->offsetX;
            if (p->groupMode.mode == 1) {
                p->driftX = -*velocity * 4;
                p->driftZ = -(u16)p->offsetZ * 4;
            }
        }
        p->damage = b->cost;
        p->damageKind = b->costFlags;
    }
}

void Ivy_InitBobbing(struct PhaseObject *s)
{
    s->offsetX = 0;
    s->unknown66 = 0;
    s->offsetZ = 0;
    s->scatterStepX = 0;
    s->unknown6E = 1;
    s->scatterStepZ = 0;
    s->bobbingTimer = 0x14;
}

void Ivy_UpdateBobbing(struct PhaseObject *s)
{
    if ((s->bobbingTimer & 3) == 0)
        s->unknown66 += s->unknown6E;
    if (--s->bobbingTimer == 0) {
        s->unknown6E = -s->unknown6E;
        s->bobbingTimer = 0x28;
    }
    s->position.y += s->unknown66;
}

u32 Terrain_GetHeightAt(void *);

void Ivy_UpdateGroundHeight(struct PhaseObject *s)
{
    if ((s32)s->frame > 7)
        s->landingHeight = (u16)Terrain_GetHeightAt(&s->position);
}

void Ivy_UpdateAnchorApproach(struct PhaseObject *actor);

void Ivy_WaitForRetarget(struct PhaseObject *p)
{
    if (--p->scatterDelay == 0) {
        p->scatterDelay = 300;
        p->retarget = (void *)Ivy_UpdateAnchorApproach;
    }
}

// confidence=low: approaches the scene anchor, then restores retarget control on expiry.

s32 Math_Atan2(s32, s32);

void ChildGroup_UpdateOrbitingMembers(void);

void Ivy_WaitForRetarget(struct PhaseObject *p);

void Ivy_UpdateAnchorApproach(struct PhaseObject *actor)
{
    s32 x, z;
    actor->goal.x = actor->target->position.x;
    actor->goal.y = actor->target->position.y;
    actor->goal.z = actor->target->position.z;
    actor->delta.x = actor->goal.x - actor->position.x;
    actor->delta.y = actor->goal.y - actor->position.y;
    actor->delta.z = actor->goal.z - actor->position.z;
    actor->targetAngle = Math_Atan2(actor->delta.x, actor->delta.z);
    x = gSineTable[(actor->targetAngle + 64) & 255];
    z = gSineTable[actor->targetAngle];
    actor->offsetX = Math_ShiftTowardZero(x, 10);
    actor->offsetZ = Math_ShiftTowardZero(z, 10);
    actor->position.x += actor->offsetX + actor->driftX;
    actor->position.z += actor->offsetZ + actor->driftX;
    actor->driftX = Math_ShiftTowardZero(actor->driftX, 1);
    actor->driftZ = Math_ShiftTowardZero(actor->driftZ, 1);
    if (--actor->scatterDelay == 0) {
        actor->scatterDelay = 300;
        PhaseObject_EnterMode(actor, 1, 3);
        actor->update = (void *)ChildGroup_UpdateOrbitingMembers;
        actor->retarget = Ivy_WaitForRetarget;
    }
}

void ColorPulse_PrepareTargetDash(void);

void Ivy_WaitForPrimaryActionCompletion(struct PhaseObject *s)
{
    void *update = s->phaseUpdate;
    if (update != 0) {
        if ((u8)Callback_InvokeActor(s, update) != 0)
            s->actionCompletions++;
    }
    if (s->actionCompletions > 1) {
        s->actionCompletions = 0;
        s->transition = (void *)ColorPulse_PrepareTargetDash;
    }
}
