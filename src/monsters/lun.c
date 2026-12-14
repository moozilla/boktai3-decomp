#include "scene/motion/scene_actor_displacement.h"
#include "debug.h"
#include "monsters/lun.h"
#include "scene/actor/scene_actor_reset.h"
#include "scene/motion/scene_actor_availability.h"
#include "player/player.h"
#include "engine/ram.h"
#include "global.h"
#include "scene/actor/scene_actor_reaction.h"
#include "npc/manager/scene_actor_animation.h"
#include "scene/motion/scene_actor_terrain.h"
#include "engine/engine.h"
#include "scene/actor/scene_actor_behavior.h"
#include "script/script_utility.h"
#include "scene/motion/scene_actor_route.h"
#include "scene/motion/scene_actor_chase.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "scene/actor/scene_actor_control_motion.h"
#include "scene/actor/scene_actor_placement.h"
#include "engine/engine_globals.h"
#include "monsters/chase_actor.h"
#include "scene/collision/contact_actor.h"
#include "engine/math/movement_curve.h"
#include "engine/video/display_sequence_inline.h"
#include "scene/actor/scene_actor_control_helpers.h"
#include "scene/actor/scene_actor_state.h"
#include "scene/collision/scene_body_api.h"
#include "engine/video/render.h"
#include "monsters/scene_actor_init_group.h"
#include "monsters/scene_actor_init_graphics.h"
#include "scene/motion/scene_actor_chase_reaction.h"
#include "scene/collision/scene_actor_contact_response.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/motion/scene_actor_turn.h"
#include "engine/math/math_shift.h"
#include "engine/math/random.h"
#include "monsters/ghoul_disc.h"
#include "scene/motion/scene_actor_terrain_reaction.h"

void SceneActorControl_OnIdle(u8 *);

void Player_IncrementActionSpeedBonus(struct Player *player, u32 value);

void Player_QueueStatusEffect(struct Player *player, s32 effect);

void Sound_PlaySong(u32 song); /* m4aSongNumStart, remembering the song per track unless muted */

static inline void Lun_SetState(struct ChaseActor *actor, u32 state, u8 phase, u32 behavior)
{
    actor->base.state = state;
    actor->base.phase = phase;
    actor->base.behavior = behavior;
    actor->base.stateTimer = 0;
    actor->base.stateEntered = 1;
}

static inline u32 Lun_TestFlags(struct ChaseActor *actor, u8 mask)
{
    struct Lun *lun = actor->base.context;
    return SceneActorPlacement_TestValue(lun->flags, mask);
}

/* The player stance that lowers the hover (see LUN_HOVER_HEIGHT_LOW). */
static inline u8 Lun_IsPlayerLow(void)
{
    u32 state = gPlayerPassageState;
    u32 result = 0;
    if (state && gPlayerInteractionMode == 5)
        result = 1;
    return result;
}

static inline void Lun_SetPlacementFlags(struct ChaseActor *actor, u16 bits)
{
    u16 *flags = &actor->base.placementFlags;
    *flags = bits | *flags;
}

static inline void Lun_ClearReactionFlags(struct ChaseActor *actor, u32 bits)
{
    u16 *flags = &actor->base.reactionFlags;
    u32 mask = ~bits;
    *flags &= mask;
}

/* Takes a collider out of contact tests (Lun_ResumeHover and Lun_EnableCollider undo it). */
static inline void Lun_DisableCollider(struct ContactCollider *collider)
{
    collider->flags |= CONTACT_COLLIDER_DISABLED;
}

static inline void Lun_SetFlags(struct Lun *lun, const u32 *mask)
{
    lun->flags |= *mask;
}

static inline void Lun_SetLatchedFlag(struct Lun *lun)
{
    u32 mask = LUN_FLAG_LATCHED;
    Lun_SetFlags(lun, &mask);
}

/* The variant (paletteOffset), also handing back its address for the second read below. */
static inline u32 Lun_ReadVariant(struct ChaseActor *actor, u16 **variantField)
{
    u16 *field = &actor->base.paletteOffset;
    u32 variant = *field;
    *variantField = field;
    return variant;
}

/* colliderB's callback. When the player touches the latch collider while the gap between
 * them is within LUN_LATCH_REACH of the hover height, the Lun latches onto the player's head
 * (behavior LUN_BEHAVIOR_LATCHED): a Klorofolun slows the player at once, a Burrnun or
 * Chillun burns or freezes them. */

void Lun_TryLatchOnPlayer(void *unused, struct ContactCollider *other, void *object)
{
    struct ChaseActor *actor;
    u16 *variant;
    s32 gap;
    s32 height;

    if (other->contactFlags != 1) {
        return;
    }
    actor = object;
    if (SceneActor_ActionsBlocked(actor))
        return;
    height = actor->base.body.position.y - gPlayers[0]->body.position.y;
    if ((Lun_IsPlayerLow()) || gPlayers[0]->actionMode == 4) {
        gap = LUN_HOVER_HEIGHT_LOW;
    } else {
        gap = LUN_HOVER_HEIGHT;
    }
    gap = Ghoul_Abs(gap - height);
    if (gap > LUN_LATCH_REACH) {
        return;
    }
    SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
    Lun_SetState(actor, SCENE_ACTOR_STATE_ACTIVE, 2, LUN_BEHAVIOR_LATCHED);
    Lun_DisableCollider(&actor->base.colliderB);
    Lun_DisableCollider(&actor->base.colliderA);
    Lun_SetPlacementFlags(actor, ROOM_ACTOR_PLACEMENT_HIDDEN);
    Lun_ClearReactionFlags(actor, 0x180);
    if (Lun_ReadVariant(actor, &variant) == LUN_VARIANT_KLOROFOLUN) {
        if (Lun_TestFlags(actor, LUN_FLAG_LATCHED))
            DEBUG_PRINT();
        Player_IncrementActionSpeedBonus(gPlayers[0], 0);
        Lun_SetLatchedFlag(actor->base.context);
        Sound_PlaySong(0x2AD);
        return;
    }
    if (Lun_TestFlags(actor, LUN_FLAG_LATCHED))
        DEBUG_PRINT();
    Lun_SetLatchedFlag(actor->base.context);
    if (*variant == LUN_VARIANT_BURRNUN) {
        Player_QueueStatusEffect(gPlayers[0], LUN_PLAYER_EFFECT_BURN);
    } else {
        Player_QueueStatusEffect(gPlayers[0], LUN_PLAYER_EFFECT_FREEZE);
    }
}

void SceneActorBehavior_ApplyContactReaction(void *, void *, void *);

void Lun_OnBodyContact(void *source, void *destination, void *actor)
{
    SceneActorBehavior_ApplyContactReaction(source, destination, actor);
}

s32 Mod(s32, s32);

void SceneActorAnimation_SelectProfileEntry(struct RoomActor *, s32);

void PlayerContact_ApplySyntheticContact(void *, u32, u32, u32, u32, u32);

/* The facing-change counter is a byte, so a start above the current value has wrapped. */
static inline s32 WrapCounter(s32 start)
{
    return start - 256;
}

/* The control while latched (LUN_CONTROL_LATCHED). Every drainPeriod frames a Klorofolun hits
 * the player with its first attack record, and a Burrnun or Chillun adds that record's power
 * to effectBuildup, burning or freezing the player each time it passes 100. Each facing
 * change of the player counts toward shaking it off (a blink every fourth); past
 * shakeOffTurns the control ends and Lun_RideOnPlayer throws it off. */
void Lun_UpdateLatched(struct ChaseActor *actor)
{
    struct Lun *lun = actor->base.context;
    s32 turns;
    if (SceneActorReaction_TakePrepared(actor)) {
        lun->shakeCounterStart = gPlayers[0]->facingChangeEffects;
        lun->effectBuildup = 0;
    }
    SceneActorAnimation_SelectProfileEntry(&actor->base, LUN_ANIMATION_LATCHED);
    if (Mod(actor->base.frameCounter, lun->drainPeriod) == 0) {
        u32 variant = actor->base.paletteOffset;
        if (variant == LUN_VARIANT_KLOROFOLUN) {
            u32 first = actor->base.attacks.power[0];
            u32 second = actor->base.attacks.knockback[0];
            u32 flags = actor->base.attacks.attributes[0];
            PlayerContact_ApplySyntheticContact(gPlayers[0], first, second, 0, variant, flags);
        } else {
            {
                u32 increment = actor->base.attacks.power[0];
                lun->effectBuildup += increment;
            }
            if (lun->effectBuildup > 100) {
                if (actor->base.paletteOffset == LUN_VARIANT_BURRNUN)
                    Player_QueueStatusEffect(gPlayers[0], LUN_PLAYER_EFFECT_BURN);
                else
                    Player_QueueStatusEffect(gPlayers[0], LUN_PLAYER_EFFECT_FREEZE);
                lun->effectBuildup = 0;
            }
        }
    }
    {
        s32 start = lun->shakeCounterStart;
        if (gPlayers[0]->facingChangeEffects < start) {
            turns = gPlayers[0]->facingChangeEffects - (WrapCounter(start));
        } else
            turns = gPlayers[0]->facingChangeEffects - start;
    }
    if (lun->shakeCount != turns) {
        if (Mod(lun->shakeCount, 4) == 0) {
            u32 mask = 0x20;
            mask |= actor->base.reactionFlags;
            actor->base.reactionFlags = mask;
        }
        lun->shakeCount = turns;
    }
    if (lun->shakeCount > lun->shakeOffTurns)
        actor->base.stepDone = 1;
}

void Lun_GetFacingFrame(u16 a, s32 *b, s32 *c);

static inline void Lun_SelectDirectionalAnimation(struct RoomActor *actor, u32 selection,
                                                  u32 variant, u32 flags)
{
    u32 force;
    u8 *restart;
    if (flags & 0x10) {
        force = 0x10;
        flags &= ~0x10;
    } else
        force = 0;
    if (!actor->drawableKind) {
        struct SceneActorAnimationSequenceDrawable *drawable;
        actor->animationIndex = selection;
        drawable = actor->drawable;
        Anim_SetSequence(&drawable->sequence, (void *)drawable->resource, (u16)selection,
                         (u8)variant, (u8)flags);
        restart = &actor->restart;
    } else {
        struct AnimSprite *tile =
            &((struct SceneActorAnimationTileDrawable *)actor->drawable)->tile;
        u8 *savedSelection;
        selection += variant;
        savedSelection = &actor->animationIndex;
        restart = &actor->restart;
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
            Anim_SetKeyframes(&((struct SceneActorAnimationTileDrawable *)actor->drawable)->tile,
                              actor->drawable, (u16)selection, 2, (u16)mode);
            if (flags & 1)
                tile->flags |= 4;
            else
                tile->flags &= ~4;
        }
    }
    *restart = 0;
}

/* The drifting pose (onAlternateEntry): the facing frame of animation slot LUN_ANIMATION_FACING. */
void Lun_UpdateDriftPose(struct RoomActor *actor)
{
    struct SceneActorProfileEntry *entry = SceneActorProfiles_GetEntryAddress(
        actor->profileId, actor->profileMode, LUN_ANIMATION_FACING);
    u32 variant, flags;
    SceneActorControl_TakeFlag(&actor->controlEntered);
    Lun_GetFacingFrame(actor->body.direction, &variant, &flags);
    Lun_SelectDirectionalAnimation(actor, entry->value, variant, flags);
}

static inline u8 TakeFlag(u8 *flag)
{
    if (*flag) {
        *flag = 0;
        return TRUE;
    }
    return FALSE;
}

void Lun_ShowThrownPose(struct ChaseActor *actor)
{
    if (TakeFlag(&actor->base.controlEntered))
        SceneActorAnimation_SelectProfileEntry(actor, LUN_ANIMATION_THROWN);
}

/* The resting pose (onStanding). */
void Lun_UpdateHoverPose(struct RoomActor *actor)
{
    struct SceneActorProfileEntry *entry = SceneActorProfiles_GetEntryAddress(
        actor->profileId, actor->profileMode, LUN_ANIMATION_FACING);
    u32 variant, flags;
    SceneActorControl_TakeFlag(&actor->controlEntered);
    SceneActorAnimation_SelectDirectionalEntry(actor, LUN_ANIMATION_HOVER);
    Lun_GetFacingFrame(actor->body.direction, &variant, &flags);
    Lun_SelectDirectionalAnimation(actor, entry->value, variant, flags);
}

extern s16 gSineTable[];

s32 Math_Atan2(s32, s32);

/* The turn control (onEntry, LUN_CONTROL_TURN): turns one eighth of a circle every fourth
 * frame until the facing octant is nextDirection's, the shorter way round (behaviorFlags bit
 * 0x10000 set: counterclockwise, adding to the direction). */
void Lun_TurnTowardNextDirection(struct ChaseActor *actor)
{
    struct SceneActorBody *body = &actor->base.body;
    struct DisplaySequenceState *sequence;
    s32 halfTurn;
    u16 *scale;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        s32 current = ((actor->base.body.direction + 0x70) >> 5) & 7;
        s32 target = ((actor->base.nextDirection + 0x70) >> 5) & 7;
        if (current == target) {
            actor->base.body.direction = actor->base.nextDirection;
            SceneActorChase_SetControl(actor, actor->base.onStanding, 0);
            actor->base.stepDone = 1;
            return;
        }
        target -= 8;
        halfTurn = 4;
        if (((u8)((current - target) & 7)) <= halfTurn) {
            SceneActorChase_ClearWordFlags(&actor->base.behaviorFlags, 0x10000);
        } else {
            SceneActorChase_SetActorFlags(actor, 0x10000);
        }
    }
    sequence = &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence;
    if (SceneActorContact_MotionFlags(actor, 0xA02F)) {
        actor->base.animationDurationScale = 64;
        scale = &actor->base.animationDurationScale;
    } else {
        u16 value = actor->base.animationDurationScale;
        scale = &actor->base.animationDurationScale;
        if (!value)
            *scale = 64;
    }
    if (!actor->base.drawableKind)
        Anim_SetDurationScale(
            &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence,
            *scale);
    else
        Anim_SetFrameDurationScale(
            &((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile, *scale);
    if (actor->base.frameCounter & 4) {
        u32 variant;
        u32 flags;
        struct SceneActorProfileEntry *entry = SceneActorProfiles_GetEntryAddress(
            actor->base.profileId, actor->base.profileMode, LUN_ANIMATION_FACING);
        SceneActorChase_SetControl(actor, actor->base.onEntry, LUN_CONTROL_TURN);
        if (SceneActorTurn_ActorFlags(actor, 0x10000))
            body->direction += 32;
        else
            body->direction -= 32;
        Lun_GetFacingFrame(body->direction, &variant, &flags);
        sequence->frameCount = 0;
        Lun_SelectDirectionalAnimation((void *)actor, entry->value, variant, flags);
    }
}

static inline u16 Lun_SetReactionFlags(struct RoomActor *actor, u16 mask)
{
    u16 *flags = &actor->reactionFlags;
    return *flags = mask | *flags;
}

/* The alert pose (LUN_CONTROL_ALERT): reaction flag 0x20 for the first 30 frames (the shared
 * code reads it as a blink), done after 60. */
void Lun_UpdateAlertPose(struct RoomActor *actor, s32 frame)
{
    struct SceneActorProfileEntry *entry = SceneActorProfiles_GetEntryAddress(
        actor->profileId, actor->profileMode, LUN_ANIMATION_ALERT);
    u32 variant, flags;
    if (actor->controlEntered)
        actor->controlEntered = 0;
    Lun_GetFacingFrame(actor->body.direction, &variant, &flags);
    Lun_SelectDirectionalAnimation(actor, entry->value, variant, flags);
    if (frame <= 29)
        Lun_SetReactionFlags(actor, 0x20);
    if (frame > 59)
        actor->stepDone = 1;
}

void Lun_ReleasePlayer(struct ChaseActor *actor);

void Lun_ResumeHover(struct ChaseActor *actor);

void Lun_BeginCurveTo(struct ChaseActor *actor, struct ContactPosition *target);

void Lun_UpdateAlertPose(struct RoomActor *actor, s32 frame);

/* The control after a knockback with motion flag 8 (Lun_UpdateHitKnockback,
 * LUN_CONTROL_HIT_RECOVERY, state 3): releases the player, and after 30 frames hovers again and
 * either resumes the chase it was on or plays the alert pose and wanders off. */
void Lun_RecoverFromHit(struct ChaseActor *actor, s32 frame)
{
    if (TakeFlag(&actor->base.controlEntered))
        Lun_ReleasePlayer(actor);
    SceneActorChase_OrReactionFlags(actor, 0x10);
    MonsterInit_SetStatusFlags(actor, 0x100000);
    if (frame > 30) {
        struct Lun *lun = actor->base.context;
        Lun_ResumeHover(actor);
        if (lun->chaseTimer) {
            SceneActorChase_SetMotionFlags(actor, 0x100);
            lun->chaseTimer = lun->chaseDuration;
            Lun_BeginCurveTo(actor, &gPlayers[0]->body.position);
            SceneActorChase_SetPhase(actor, 2, LUN_BEHAVIOR_CHASE);
        } else {
            SceneActorChase_SetControl(actor, Lun_UpdateAlertPose, LUN_CONTROL_ALERT);
            SceneActorChase_SetPhase(actor, 1, LUN_ALERT_LOST);
            actor->base.body.direction = actor->base.tracking.heading;
            actor->base.animationDurationScale = 64;
        }
    }
}

void SparkParticle_Spawn(const void *, u32, const void *, s32, s32, s32, s32, s32);

/* RoomActor.motionFlags through a signed 16-bit view (the sign extension is part of the match). */
static inline s32 Lun_SetMotionFlags(u16 mask, struct SceneActorReactionMotionFlags *flags)
{
    return flags->bits = mask | flags->bits;
}

static inline s32 Lun_KeepMotionFlags(struct SceneActorReactionMotionFlags *flags, u32 mask)
{
    return flags->bits = mask & flags->bits;
}

static inline void Lun_SetStatusFlags(struct ChaseActor *actor, u32 bits)
{
    u32 mask = bits;
    u32 *flags = &actor->base.statusFlags;
    *flags |= mask;
}

inline static u16 Lun_AddPlacementFlags(struct ChaseActor *actor, u32 mask)
{
    u16 *flags = &actor->base.placementFlags;
    return *flags = mask | (*flags);
}

/* The hit reaction (onReaction): the knockback displacement, with sparks every 12 frames
 * when motion flag 8 is set (a strong hit, set by the shared reaction code; its sound 0x12A
 * plays on entry). Then: after a strong hit, Lun_RecoverFromHit; while chasing, the chase
 * resumes; otherwise the alert pose and LUN_ALERT_LOST. */
void Lun_UpdateHitKnockback(struct ChaseActor *actor, s32 frame)
{
    struct Lun *lun = actor->base.context;
    if (TakeFlag(&actor->base.controlEntered)) {
        Lun_SetMotionFlags(0x20, (struct SceneActorReactionMotionFlags *)&actor->base.motionFlags);
        if (actor->base.motionFlags & 8)
            Sound_PlaySong(0x12A);
        Lun_DisableCollider(&actor->base.colliderB);
        Lun_DisableCollider(&actor->base.colliderA);
        Lun_AddPlacementFlags(actor, ROOM_ACTOR_PLACEMENT_HIDDEN);
    }
    if ((Mod(frame, 12) == 0) && SceneActorBehavior_MotionBits(8, actor)) {
        struct ContactPackedVector range;
        range.x = 20;
        range.y = 20;
        range.z = 20;
        SparkParticle_Spawn(&actor->base.body.position, (Random_NextSample() & 3) + 1, &range,
                            actor->base.body.direction + 128, 10, 6, 2, 2);
    }
    Lun_SetStatusFlags(actor, 0x100000);
    if (SceneActorDisplacement_Step(&actor->base)) {
        actor->base.stepDone = 1;
        Lun_KeepMotionFlags((struct SceneActorReactionMotionFlags *)&actor->base.motionFlags,
                            ~0x120);
        {
            SceneActorChase_ClearWordFlags(&actor->base.behaviorFlags, 0x80);
        }
        Lun_SetStatusFlags(actor, 0x100000);
        lun->hoverPhase = 0;
        {
            u16 strongHit = 8;
            if (actor->base.motionFlags & strongHit) {
                MonsterInit_SetState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
                SceneActorChase_SetControl(actor, Lun_RecoverFromHit, LUN_CONTROL_HIT_RECOVERY);
                Lun_KeepMotionFlags(
                    (struct SceneActorReactionMotionFlags *)&actor->base.motionFlags, ~8);
                actor->base.animationDurationScale = 64;
            } else if (lun->chaseTimer) {
                Lun_SetMotionFlags(
                    0x100, (struct SceneActorReactionMotionFlags *)&actor->base.motionFlags);
                lun->chaseTimer = lun->chaseDuration;
                Lun_BeginCurveTo(actor, &gPlayers[0]->body.position);
                MonsterInit_SetState(actor, SCENE_ACTOR_STATE_ACTIVE, 2, LUN_BEHAVIOR_CHASE);
                Lun_ResumeHover(actor);
            } else {
                actor->base.body.direction = actor->base.tracking.heading;
                SceneActorChase_SetControl(actor, Lun_UpdateAlertPose, LUN_CONTROL_ALERT);
                MonsterInit_SetState(actor, SCENE_ACTOR_STATE_ACTIVE, 1, LUN_ALERT_LOST);
                actor->base.body.direction = actor->base.tracking.heading;
                actor->base.animationDurationScale = 64;
                Lun_ResumeHover(actor);
            }
        }
    }
}

void *Bestiary_GetEntryForActor(u32, u32);

void Bestiary_UnlockEntry(void *);

/* The defeat control (onDefeat): the defeat animation, then the drop script, the defeat
 * script (keyword 'D', with the position, script arguments, hit owners and body id), the
 * Monster Book entry, and the withdrawn state (state 1, behavior 2 hides it). */
void Lun_UpdateDefeat(struct ChaseActor *actor)
{
    s32 values[8];
    struct ScriptUtilityArguments arguments;
    u16 script;
    if (TakeFlag(&actor->base.controlEntered)) {
        SceneActorAnimation_SelectProfileEntry((void *)actor, LUN_ANIMATION_DEFEAT);
        SceneActorPlacement_PlayCategoryEventSound(actor);
        {
            SceneActorChase_ClearWordFlags(&actor->base.statusFlags, 0x100000);
        }
        Lun_DisableCollider(&actor->base.colliderB);
        Lun_DisableCollider(&actor->base.colliderA);
        MonsterInit_SetMotionFlags(actor, ROOM_ACTOR_PLACEMENT_HIDDEN);
        Lun_ReleasePlayer(actor);
    }
    if (actor->base.restart) {
        actor->base.stepDone = 1;
        SceneActorBehavior_CallDropScript(actor);
        script = (u16)actor->base.defeatScript;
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
        if (!SceneActorChase_QueryMotionFlagComponent(actor, 0x4000) &&
            (u32)(actor->base.category - 11) > 2)
            Bestiary_UnlockEntry(
                Bestiary_GetEntryForActor(actor->base.category, actor->base.paletteOffset));
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
        MonsterInit_SetState(actor, SCENE_ACTOR_STATE_WITHDRAWN, 0, SCENE_ACTOR_WITHDRAWN_HIDE_OFFSCREEN);
    }
}

/* A horizontal motion vector of the given speed toward a direction. */
static inline void Lun_MotionToward(struct ContactPosition *out, u32 angle, s32 speed)
{
    out->x = Math_ShiftTowardZero(gSineTable[(angle + 64) & 255] * speed, 12);
    out->y = 0;
    out->z = Math_ShiftTowardZero(gSineTable[angle & 255] * speed, 12);
}

s32 Callback_InvokeActor(void *, void *);

void Anim_SetDurationScale(void *, u32);

void Anim_SetFrameDurationScale(void *, u32);

/* Steps toward the curve's current point; 1 once within 32 units of it. */
static inline u8 Lun_ApproachCurvePoint(struct ChaseActor *actor,
                                        const struct SceneActorMotionSubject *point, s32 speed)
{
    struct SceneActorBody *body = &actor->base.body;
    s16 dx = point->position.x - body->position.x;
    s16 dz = point->position.z - body->position.z;
    if ((dx < 0 ? -dx : dx) <= 32 && (dz < 0 ? -dz : dz) <= 32)
        return 1;
    if (dx || dz) {
        body->direction = Math_Atan2(dx, dz);
        body->motion.x +=
            Math_ShiftTowardZero(gSineTable[(body->direction + 64) & 255] * speed, 12);
        body->motion.z += Math_ShiftTowardZero(gSineTable[body->direction] * speed, 12);
    }
    return 0;
}

static inline void Lun_UpdateRouteAnimationScale(struct ChaseActor *actor)
{
    u16 *scale = SceneActorChase_PrepareAnimationScale(actor, 0xA02F);
    if (actor->base.drawableKind == 0)
        Anim_SetDurationScale(
            &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence,
            *scale);
    else
        Anim_SetFrameDurationScale(
            &((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile, *scale);
}

void Lun_UpdateSway(struct ChaseActor *actor);

void Lun_SelectRandomRouteEntry(struct SceneActorRouteCursor *p);

u8 Lun_StepCurve(struct ChaseActor *actor);

/* The terrain cell under a position (0 off the map), also handing the position back. */
static inline s32 Lun_CellIndex(const struct ContactPosition *position,
                                struct ContactPosition **out)
{
    s32 x = position->x >> 8;
    s32 z = position->z >> 8;
    *out = (void *)position;
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        return 0;
    return gTerrainMap->rows[z] + x;
}

/* LUN_ACTION_WANDER: drifts along the curve to the chosen route point, swaying, at the speed
 * Lun_GetCurveSpeed gives; at the end of each curve it keeps its momentum as driftMotion and
 * starts a curve to another random route point (Lun_TurnToDestination turns it first). */
void Lun_Wander(struct ChaseActor *actor)
{
    struct Lun *lun = actor->base.context;
    s32 speed;
    struct ContactPosition target;
    u32 mask;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, LUN_CONTROL_DRIFT);
        ZeroFill8(&lun->driftMotion);
        lun->swayStep = 1;
    }
    if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque))
        return;
    speed = Callback_InvokeActor(actor, actor->base.animationQuery.opaque);
    Lun_UpdateRouteAnimationScale(actor);
    Lun_UpdateSway(actor);
    if (Lun_ApproachCurvePoint(actor, &lun->curveSubject, speed) && Lun_StepCurve(actor)) {
        struct SceneActorRouteCursor *route;
        struct ContactPosition *p;
        struct ContactPosition *point;
        s32 height;
        u32 kind;
        u16 cell;
        Lun_MotionToward(&lun->driftMotion, actor->base.body.direction, speed);
        route = &lun->route.cursor;
        Lun_SelectRandomRouteEntry(route);
        p = &target;
        p->x = route->point->x;
        p->z = route->point->z;
        cell = SceneActorTerrain_GetCell(Lun_CellIndex(p, &point))->shapeAndHeight;
        kind = cell >> 4;
        mask = 15;
        mask &= cell;
        height = mask << 8;
        switch (kind) {
            case 1:
                height -= (u8)p->z;
                break;
            case 2:
                height -= (u8)p->x;
                break;
        }
        p->y = height;
        Lun_BeginCurveTo(actor, point);
    }
    actor->base.stateTimer++;
}

/* LUN_ACTION_TURN: the turn control faces the new destination while the carried drift
 * halves every 4 frames; then it chases (motion flag 0x100) or wanders. */
void Lun_TurnToDestination(struct ChaseActor *actor)
{
    struct Lun *lun = actor->base.context;
    if (TakeFlag(&actor->base.stateEntered))
        SceneActorChase_SetControl(actor, actor->base.onEntry, LUN_CONTROL_TURN);
    actor->base.body.motion.x += lun->driftMotion.x;
    actor->base.body.motion.z += lun->driftMotion.z;
    if (Mod(actor->base.stateTimer, 4) == 0) {
        lun->driftMotion.x >>= 1;
        lun->driftMotion.z >>= 1;
    }
    if (actor->base.stepDone) {
        u16 chasing = SceneActorChase_QueryMotionFlagComponent(actor, 0x100);
        if (chasing)
            SceneActorChase_SetPhase(actor, 2, LUN_BEHAVIOR_CHASE);
        else
            SceneActorChase_SetBehavior(actor, LUN_ACTION_WANDER);
    } else
        actor->base.stateTimer++;
}

void Lun_SetCurveEndpoints(struct ChaseActor *, struct ContactPosition *);

/* LUN_ACTION_WAIT: rests (onStanding) while the hover rises; once heightOffset reaches
 * LUN_WANDER_HEIGHT and 60 frames have passed, it picks a random route point and turns
 * toward it (LUN_ACTION_TURN). */
void Lun_WaitThenWander(struct ChaseActor *actor)
{
    struct Lun *lun = actor->base.context;
    struct ContactPosition destination;
    struct ContactPosition *target, *endpoint;
    struct ContactPosition *position;

    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        SceneActorChase_SetControl(actor, actor->base.onStanding, 0);
        lun->hoverPhase = 0;
    }
    if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque))
        return;
    if ((s16)actor->base.heightOffset >= LUN_WANDER_HEIGHT && (s32)actor->base.stateTimer > 60) {
        struct SceneActorRouteCursor *route;

        actor->base.heightOffset = LUN_WANDER_HEIGHT;
        route = &lun->route.cursor;
        Lun_SelectRandomRouteEntry(route);
        target = &destination;
        target->x = route->point->x;
        target->z = route->point->z;
        {
            s32 cellX = target->x >> 8, cellZ = target->z >> 8;
            endpoint = target;
            target->y = Chase_HeightAt(Chase_CellIndex(cellX, cellZ), target);
        }

        Lun_SetCurveEndpoints(actor, endpoint);
        Lun_StepCurve(actor);
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, LUN_ACTION_TURN);
        position = &actor->base.body.position;
        target = &destination;
        target->x -= position->x;
        endpoint->y -= position->y;
        endpoint->z -= position->z;

        actor->base.nextDirection = Math_Atan2(target->x, endpoint->z);
        ZeroFill8(&lun->driftMotion);
    }
    actor->base.stateTimer++;
}

static inline void Lun_Blink(struct ChaseActor *actor)
{
    u32 mask = 0x20;
    mask |= actor->base.reactionFlags;
    actor->base.reactionFlags = mask;
}

static inline void Lun_EnableCollider(struct ContactCollider *collider)
{
    u32 mask = ~CONTACT_COLLIDER_DISABLED;
    collider->flags &= mask;
}

/* LUN_ACTION_RECOVER: lies on the ground after being thrown off (LUN_FLAG_GROUNDED, so the
 * hover stops), hittable again, blinking every 8 frames and then every 3 after 40; after 60
 * it rises from where it lies and waits (LUN_ACTION_WAIT). */
void Lun_UpdateRecovery(struct ChaseActor *actor)
{
    struct Lun *lun = actor->base.context;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
        SceneActorAnimation_SelectProfileEntry((void *)actor, LUN_ANIMATION_RECOVER);
        lun->flags |= LUN_FLAG_GROUNDED;
        Lun_EnableCollider(&actor->base.colliderB);
        Lun_EnableCollider(&actor->base.colliderA);
        {
            u16 *flags = &actor->base.placementFlags;
            u32 mask = ~ROOM_ACTOR_PLACEMENT_HIDDEN;
            mask &= *flags;
            *flags = mask;
        }
    }
    if ((s32)actor->base.stateTimer < 40) {
        if (Mod(actor->base.stateTimer, 8) == 0)
            Lun_Blink(actor);
    } else if (Mod(actor->base.stateTimer, 3) == 0)
        Lun_Blink(actor);
    if ((s32)actor->base.stateTimer > 60) {
        actor->base.heightOffset += actor->base.body.position.y - actor->base.groundHeight;
        Lun_ResumeHover(actor);
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, LUN_ACTION_WAIT);
    }
    actor->base.stateTimer++;
}

void Lun_ShowThrownPose(struct ChaseActor *actor);

static inline u32 *Lun_KeepFlags(u32 *field, u32 mask)
{
    *field &= mask;
    return field;
}

/* LUN_ACTION_THROWN: shaken off (or thrown by script command 6), it lets go of the player and
 * is flung in a random direction with no hover (status bit 0x100000 cleared) until it lands
 * (status bit 0x10), then lies there (LUN_ACTION_RECOVER). */
void Lun_UpdateThrownOff(struct ChaseActor *actor)
{
    struct Lun *lun = actor->base.context;
    u8 entered = SceneActorControl_TakeFlag(&actor->base.stateEntered);
    u32 *flags = &actor->base.statusFlags;
    u32 mask;
    if (entered) {
        u8 angle;
        SceneActorChase_SetControl(actor, Lun_ShowThrownPose, LUN_CONTROL_THROWN);
        Lun_ReleasePlayer(actor);
        angle = Random_NextSample() & 255;
        ZeroFill8(&lun->driftMotion);
        actor->base.secondaryMotion.x = Math_ShiftTowardZero(gSineTable[angle] * 12, 12);
        actor->base.secondaryMotion.y = 10;
        actor->base.secondaryMotion.z =
            Math_ShiftTowardZero(gSineTable[(angle + 64) & 255] * 12, 12);
        flags = Lun_KeepFlags(&actor->base.statusFlags, ~0x100000);
    }
    SceneActorChase_SetActorFlags(actor, 0x2000);
    mask = 0x10;
    if (*flags & mask) {
        *flags |= 0x100000;
        ZeroFill8(&actor->base.secondaryMotion);
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, LUN_ACTION_RECOVER);
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
    }
    actor->base.stateTimer++;
}

static void *sLunActionHandlers[] = {
    [LUN_ACTION_WAIT] = Lun_WaitThenWander,    [LUN_ACTION_TURN] = Lun_TurnToDestination,
    [LUN_ACTION_WANDER] = Lun_Wander,          [LUN_ACTION_THROWN] = Lun_UpdateThrownOff,
    [LUN_ACTION_RECOVER] = Lun_UpdateRecovery,
};

void Lun_InstallActionTable(struct ChaseActor *actor)
{
    actor->base.actionCallbacks = sLunActionHandlers;
}

static inline u8 Lun_IsLatched(struct Lun *lun)
{
    u32 mask = LUN_FLAG_LATCHED;
    if (lun->flags & mask)
        return 1;
    return 0;
}

/* Script command 6 (scriptCommands[6]): throws a latched Lun off the player. */
void Lun_ScriptThrowOff(struct ChaseActor *actor)
{
    if (!SceneActor_ActionsBlocked(actor) && Lun_IsLatched(actor->base.context)) {
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, LUN_ACTION_THROWN);
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0x10);
    }
}

static inline void Lun_SetHeightFromGround(struct ChaseActor *actor)
{
    u32 ground = actor->base.groundHeight;
    actor->base.body.position.y = actor->base.heightOffset + ground;
}

/* Every frame: holds the Lun LUN_HOVER_HEIGHT (or LUN_HOVER_HEIGHT_LOW) above the ground,
 * easing up along a sine while rising and correcting by 2 when more than 0x10 off, and bobs
 * the sprite. Not while grounded, latched or thrown, or with status bit 0x100000 clear. */
void Lun_UpdateHoverHeight(struct ChaseActor *actor)
{
    struct Lun *lun = actor->base.context;
    s32 delta, magnitude;
    s32 hover;

    if (SceneActorPlacement_IsUnavailable((void *)actor))
        return;
    {
        u32 mask = LUN_FLAG_GROUNDED;
        if (SceneActorPlacement_TestValue(lun->flags, mask))
            return;
    }
    if ((u8)(actor->base.controlKind - LUN_CONTROL_LATCHED) <=
        LUN_CONTROL_THROWN - LUN_CONTROL_LATCHED) {
        Lun_SetHeightFromGround(actor);
        return;
    }
    if (!SceneActorPlacement_ReadFlags32((void *)actor, 0x100000)) {
        Lun_SetHeightFromGround(actor);
        return;
    }
    if (Lun_IsPlayerLow() || gPlayers[0]->actionMode == 4)
        hover = LUN_HOVER_HEIGHT_LOW;
    else
        hover = LUN_HOVER_HEIGHT;
    if ((s16)actor->base.heightOffset < hover) {
        actor->base.heightOffset += Math_ShiftTowardZero(gSineTable[lun->hoverPhase], 9);
        if (lun->hoverPhase <= 0x3f)
            lun->hoverPhase++;
        actor->base.body.position.y = actor->base.groundHeight + actor->base.heightOffset;
    }
    delta = actor->base.groundHeight + hover - actor->base.body.position.y;
    magnitude = delta >= 0 ? delta : -delta;
    if (magnitude > 0x10) {
        if (delta < 0)
            actor->base.heightOffset -= 2;
        else
            actor->base.heightOffset += 2;
    }
    Lun_SetHeightFromGround(actor);
    {
        struct SceneActorRegistrySequenceDrawable *drawable = actor->base.drawable;
        drawable->position.y += Math_ShiftTowardZero(gSineTable[lun->hoverPhase] * 32, 12);
    }
    lun->hoverPhase += 2;
}

/* The sideways bulge of the curve (Lun_StepCurve): swings between -320 and 320 by 12 a frame. */
void Lun_UpdateSway(struct ChaseActor *actor)
{
    struct Lun *lun = actor->base.context;
    if (lun->sway > 320) {
        lun->swayStep = -1;
        lun->sway = 320;
    } else if (lun->sway < -320) {
        lun->swayStep = 1;
        lun->sway = -320;
    }
    lun->sway += lun->swayStep * 12;
}

u8 *Path_GetPointData(u8 *);

/* Picks a random point of the route (keyword 'r'), never the current one twice in a row. */
void Lun_SelectRandomRouteEntry(struct SceneActorRouteCursor *route)
{
    struct SceneActorRouteCursor *cursor = route;
    u8 index;
    index = Mod(Random_NextSample(), route->definition->pointCount);
    if (index == route->pointIndex)
        index = Mod(index + 1, route->definition->pointCount);
    cursor->pointIndex = index;
    cursor->waitTimer = 0;
    cursor->point = (void *)(Path_GetPointData((void *)cursor->definition) +
                             cursor->pointIndex * sizeof(*cursor->point));
}

void Lun_OnBodyContact(void *, void *, void *);

void Lun_TryLatchOnPlayer(void *unused, struct ContactCollider *other, void *object);

void SceneActorCollision_InitBody(void *, void *, void *, void *, void *);

void Collider_Init(void *, u16, u32, u32, u32, const void *, const void *);

void Collider_SetAttackProperties(void *, s32, s32, s32, s32, s32);

void Collider_SetPosition(void *, void *, u32);

void Collider_SetCallback(void *, void *, void *);

/* The body collider takes hits; the shorter colliderB is the latch (Lun_TryLatchOnPlayer). */
void Lun_InitColliders(struct ChaseActor *actor)
{
    struct ContactPackedVector bodySize, bodyOffset, latchSize, latchOffset;
    bodySize.x = 0x10;
    bodySize.y = 0x80;
    bodySize.z = 0x10;
    bodyOffset.x = 0;
    bodyOffset.y = 0;
    bodyOffset.z = 0;
    SceneActorCollision_InitBody(actor, &bodySize, &bodyOffset, Lun_OnBodyContact, actor);
    latchSize.x = 0x10;
    latchSize.y = 0x54;
    latchSize.z = 0x10;
    latchOffset.x = 0;
    latchOffset.y = 0;
    latchOffset.z = 0;
    {
        u32 flags = 0x2003;
        Collider_Init(&actor->base.colliderB, actor->base.body.id, flags, 0, 0x10, &latchSize,
                      &latchOffset);
    }
    Collider_SetAttackProperties(&actor->base.colliderB, 0, 0, 0, 0, 0);
    Collider_SetPosition(&actor->base.colliderB, &actor->base.body.position, 0);
    Collider_SetCallback(&actor->base.colliderB, Lun_TryLatchOnPlayer, actor);
}

/* Speed along a curve by how far along it is (curveTime / 128): slow start, fast finish. */
static u32 sLunCurveSpeeds[8] = {2, 3, 4, 6, 8, 9, 10, 12};

u32 Lun_GetCurveSpeed(void *object)
{
    struct ChaseActor *actor = object;
    struct Lun *lun = actor->base.context;
    s32 step = lun->curveTime >> 7;
    s16 index = step;
    if (step > 7)
        index = 7;
    return sLunCurveSpeeds[index];
}

void Lun_SetCurveEndpoints(struct ChaseActor *actor, struct ContactPosition *target)
{
    struct Lun *lun = actor->base.context;
    lun->curveStart.route = actor->base.body.position;
    lun->curveEnd = *target;
    lun->curveTime = 0;
}

/* Moves curveSubject (the point Lun_ApproachCurvePoint steers at) one step of 128 along the
 * curve from curveStart to curveEnd, bent sideways by sway; 1 once the curve is done. */
u8 Lun_StepCurve(struct ChaseActor *actor)
{
    struct Lun *lun = actor->base.context;
    struct ContactPosition start, end;
    start = lun->curveStart.route;
    start.y = 0;
    end = lun->curveEnd;
    end.y = 0;
    MovementCurve_InterpolatePosition(&lun->curveSubject.position, &start, &end, 1, lun->curveTime,
                                      0, lun->sway);
    if (lun->curveTime >= 1024)
        return 1;
    lun->curveTime += 128;
    return 0;
}

s32 SceneActorProfiles_FindOrAdd(u32, u32);

void Lun_InitProfile(struct ChaseActor *actor)
{
    actor->base.profileId = SceneActorProfiles_FindOrAdd(MONSTER_CATEGORY_LUN, 0);
}

/* routeReset: clears the curve, hover, sway and latch state and shows the resting pose. */
void Lun_ResetRoute(struct ChaseActor *actor)
{
    struct Lun *lun = actor->base.context;
    lun->curveTime = 0;
    lun->hoverPhase = 0;
    lun->swayStep = 1;
    lun->sway = 0;
    lun->shakeCount = 0;
    lun->shakeCounterStart = 0;
    lun->flags = 0;
    ZeroFill8(&lun->curveStart);
    ZeroFill8(&lun->curveEnd);
    ZeroFill8(&lun->driftMotion);
    SceneActorAnimation_SelectDirectionalEntry(actor, LUN_ANIMATION_HOVER);
    {
        struct SceneActorControlMotionDrawable *drawable = actor->base.drawable;
        DisplaySequence_StepState(drawable, &drawable->sequence);
    }
}

/* Hovers again: status bit 0x100000 on, LUN_FLAG_GROUNDED off, both colliders and the
 * sprite back. */
void Lun_ResumeHover(struct ChaseActor *actor)
{
    struct Lun *lun = actor->base.context;
    u32 mask = 0x100000;
    struct ContactCollider *colliderA;
    actor->base.statusFlags |= mask;
    SceneActorChase_ClearWordFlags(&lun->flags, LUN_FLAG_GROUNDED);
    {
        struct ContactCollider *colliderB = &actor->base.colliderB;
        u32 mask;
        mask = ~CONTACT_COLLIDER_DISABLED;
        colliderB->flags = mask & colliderB->flags;
        colliderA = &actor->base.colliderA;
        mask &= colliderA->flags;
        colliderA->flags = mask;
    }
    {
        u16 *flags = &actor->base.placementFlags;
        u32 mask;
        mask = ~ROOM_ACTOR_PLACEMENT_HIDDEN;
        *flags &= mask;
    }
}

/* Folds a direction into one of five drawn facings (0 front .. 4 back) and a mirror flag
 * for the three facings drawn flipped. */
void Lun_GetFacingFrame(u16 direction, s32 *frame, s32 *mirror)
{
    s32 octant = ((direction + 0x70) >> 5) & 7;
    if (octant > 4) {
        *frame = 8 - octant;
        *mirror = 1;
    } else {
        *frame = octant;
        *mirror = 0;
    }
}

/* Starts a curve to target and turns toward it first (LUN_ACTION_TURN). */
void Lun_BeginCurveTo(struct ChaseActor *actor, struct ContactPosition *target)
{
    struct Lun *lun = actor->base.context;
    struct ContactPosition delta;
    Lun_SetCurveEndpoints(actor, target);
    Lun_StepCurve(actor);
    SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, LUN_ACTION_TURN);
    Chase_Delta(&delta, &actor->base.body.position, target);
    actor->base.nextDirection = Math_Atan2(delta.x, delta.z);
    ZeroFill8(&lun->driftMotion);
}

void Lun_StopChase(struct ChaseActor *actor)
{
    struct Lun *lun = actor->base.context;
    struct SceneActorChaseTracking *tracking;
    u32 mask;
    SceneActorChase_ClearMotionFlagComponent(actor, 0x100);
    tracking = &actor->base.tracking;
    mask = ~8;
    tracking->flags &= mask;
    lun->chaseTimer = 0;
}

static inline u16 Lun_TestMotionFlags(struct ChaseActor *actor, u32 mask)
{
    mask &= actor->base.motionFlags;
    return mask;
}

/* Every frame: a chase lasts chaseDuration frames (keyword 'l') from the last sighting
 * (Lun_StartOrRenewChase renews it); when it runs out the Lun gives up and heads for a
 * random route point. */
void Lun_UpdateChaseTimer(struct ChaseActor *actor)
{
    struct Lun *lun = actor->base.context;
    if (!Lun_TestMotionFlags(actor, 0x100)) {
        lun->chaseTimer = 0;
    } else if (lun->chaseTimer) {
        lun->chaseTimer--;
    } else {
        struct ContactPosition target;
        struct ContactPosition *p;
        struct SceneActorRouteCursor *route = &lun->route.cursor;
        u16 cell;
        u32 kind;
        s32 height;
        Lun_SelectRandomRouteEntry(route);
        p = &target;
        p->x = route->point->x;
        p->z = route->point->z;
        cell = SceneActorTerrain_GetCell(SceneActorTerrain_GetCellIndex(p))->shapeAndHeight;
        kind = cell >> 4;
        {
            u32 mask = 15;
            mask &= cell;
            height = mask << 8;
        }
        switch (kind) {
            case 1:
                height -= (u8)p->z;
                break;
            case 2:
                height -= (u8)p->x;
                break;
        }
        p->y = height;
        Lun_BeginCurveTo(actor, &target);
        Lun_StopChase(actor);
    }
}

static inline u32 Lun_TestBehaviorFlags(struct ChaseActor *actor, u32 mask)
{
    mask &= actor->base.behaviorFlags;
    return mask;
}

/* The ground height at a position: the cell's height, less the position within a slope. */
static inline s32 Lun_GroundHeightAt(s32 cellIndex, struct ContactPosition *p)
{
    u32 cell = SceneActorTerrain_GetCell(cellIndex)->shapeAndHeight;
    u32 kind = cell >> 4;
    u32 mask = 15;
    s32 height;
    mask &= cell;
    height = mask << 8;
    switch (kind) {
        case 1:
            height -= (u8)p->z;
            break;
        case 2:
            height -= (u8)p->x;
            break;
    }
    return height;
}

/* While thrown (behaviorFlags 0x2000): bounces back off ground higher than its own. */
void Lun_BounceOffRaisedTerrain(struct ChaseActor *actor)
{
    struct ContactPosition target;
    if (Lun_TestBehaviorFlags(actor, 0x2000)) {
        struct ContactPosition *p = &target;
        struct ContactPosition *position = &actor->base.body.position;
        struct ContactPosition *offset = &actor->base.secondaryMotion;
        s32 height;
        p->x = offset->x + position->x;
        p->y = offset->y + position->y;
        p->z = offset->z + position->z;
        height = Lun_GroundHeightAt(SceneActorTerrain_GetCellIndex(&target), &target);
        if (actor->base.groundHeight < height) {
            s32 x = -actor->base.secondaryMotion.x;
            s32 z;
            actor->base.secondaryMotion.x = x;
            z = -actor->base.secondaryMotion.z;
            actor->base.secondaryMotion.z = z;
            actor->base.body.motion.x = 0;
            actor->base.body.motion.z = 0;
        }
    }
}

/* contactQuery: the tracked player is in sight (tracking flag 2), within 0x200 vertically and
 * closer than the sight limit; then it flags the sighting (reaction 0x80, tracking 0x10). */
u32 Lun_CheckPlayerInReach(struct ChaseActor *actor)
{
    struct SceneActorChaseTracking *tracking;
    s32 distance;
    if (!SceneActorChase_TrackingFlags(&actor->base.tracking, 2)) {
        return 0;
    }
    tracking = &actor->base.tracking;
    {
        s32 mask = ~2;
        mask &= tracking->flags;
        tracking->flags = mask;
    }
    distance = actor->base.body.position.y -
               ((struct SceneActorChasePlayer *)gPlayers[0])->target.position.y;
    if (distance < 0)
        distance = -distance;
    if (distance > 0x200)
        goto zero;
    if (actor->base.tracking.distance >= actor->base.tracking.limit) {
        return 0;
    }
    goto one;
zero:
    return 0;
one: {
    u32 mask = 0x80;
    mask |= actor->base.reactionFlags;
    actor->base.reactionFlags = mask;
}
    {
        u32 mask = 0x10;
        mask |= tracking->flags;
        tracking->flags = mask;
    }
    return 1;
}

/* reactionGate, on sighting the player: renews a running chase, otherwise raises the alert
 * (LUN_ALERT_FOUND). */
void Lun_StartOrRenewChase(struct ChaseActor *actor)
{
    struct Lun *lun = actor->base.context;
    u32 mask = 0x100;
    u16 flags = actor->base.motionFlags;
    u16 chasing = flags & mask;
    if (chasing) {
        lun->chaseTimer = lun->chaseDuration;
    } else {
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0x10);
        SceneActorChase_SetPhase(actor, 1, LUN_ALERT_FOUND);
        {
            struct SceneActorChaseTracking *tracking = &actor->base.tracking;
            u32 bit = 8;
            bit |= tracking->flags;
            tracking->flags = bit;
        }
    }
}

static inline u8 Lun_TestBits(u32 value, u32 mask)
{
    if (value & mask)
        return 1;
    return 0;
}

static inline u8 Lun_HasLatched(struct Lun *lun)
{
    u32 mask = LUN_FLAG_LATCHED;
    return Lun_TestBits(lun->flags, mask);
}

/* Ends a latch: a Klorofolun takes back the slow it put on the player. */
void Lun_ReleasePlayer(struct ChaseActor *actor)
{
    if (!Lun_HasLatched(actor->base.context))
        return;
    if (actor->base.paletteOffset == LUN_VARIANT_KLOROFOLUN) {
        gPlayers[0]->movementSpeedReduction--;
    }
    {
        u32 *flags = &((struct Lun *)actor->base.context)->flags;
        u32 clearMask = ~LUN_FLAG_LATCHED;
        *flags &= clearMask;
    }
}

void Lun_UpdateHoverHeight(struct ChaseActor *actor);

void Lun_UpdateChaseTimer(struct ChaseActor *actor);

u32 Lun_UpdateHoverAndChase(struct ChaseActor *actor)
{
    Lun_UpdateHoverHeight(actor);
    Lun_UpdateChaseTimer(actor);
    return 1;
}

void Lun_BounceOffRaisedTerrain(struct ChaseActor *actor);

u32 Lun_UpdateTerrainBounce(struct ChaseActor *actor)
{
    Lun_BounceOffRaisedTerrain(actor);
    return 1;
}

/* LUN_BEHAVIOR_CHASE: drifts along curves like Lun_Wander, each one ending where the player
 * was when it began; the latch collider does the rest. */
void Lun_ChasePlayer(struct ChaseActor *actor)
{
    struct Lun *lun = actor->base.context;
    s32 speed;
    struct ContactPosition delta;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, LUN_CONTROL_DRIFT);
        ZeroFill8(&lun->driftMotion);
        lun->swayStep = 1;
    }
    Callback_InvokeActor(actor, actor->base.contactQuery.opaque);
    speed = Callback_InvokeActor(actor, actor->base.animationQuery.opaque);
    Lun_UpdateRouteAnimationScale(actor);
    Lun_UpdateSway(actor);
    if (Lun_ApproachCurvePoint(actor, &lun->curveSubject, speed) && Lun_StepCurve(actor)) {
        Lun_SetCurveEndpoints(actor, &gPlayers[0]->body.position);
        Lun_StepCurve(actor);
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, LUN_ACTION_TURN);
        Chase_Delta(&delta, &actor->base.body.position, &gPlayers[0]->body.position);
        actor->base.nextDirection = Math_Atan2(delta.x, delta.z);
    }
    actor->base.stateTimer++;
}

/* LUN_BEHAVIOR_LATCHED: moves with the player (curveStart holds the player's last position)
 * while Lun_UpdateLatched runs; when that ends the Lun is thrown off (LUN_ACTION_THROWN). */
void Lun_RideOnPlayer(struct ChaseActor *actor)
{
    struct Lun *lun = actor->base.context;
    struct ContactPosition delta;
    if (TakeFlag(&actor->base.stateEntered)) {
        SceneActorChase_SetControl(actor, Lun_UpdateLatched, LUN_CONTROL_LATCHED);
        lun->curveStart.player = gPlayers[0]->body.position;
        Lun_StopChase(actor);
    }
    Chase_Delta(&delta, &lun->curveStart.route, (void *)&gPlayers[0]->body.position);
    actor->base.body.motion.x += delta.x;
    actor->base.body.motion.z += delta.z;
    lun->curveStart.player = gPlayers[0]->body.position;
    if (actor->base.stepDone) {
        SceneActorChase_SetBehavior(actor, LUN_ACTION_THROWN);
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0x10);
    } else {
        actor->base.stateTimer++;
    }
}

static void *sLunBehaviorHandlers[] = {
    [LUN_BEHAVIOR_LATCHED] = Lun_RideOnPlayer,
    [LUN_BEHAVIOR_CHASE] = Lun_ChasePlayer,
};

void Lun_InstallBehaviorTable(struct ChaseActor *actor)
{
    actor->base.behaviorCallbacks = sLunBehaviorHandlers;
}

static inline u16 Lun_AddMotionFlags(struct ChaseActor *actor, u32 mask)
{
    u16 *flags = &actor->base.motionFlags;
    return *flags = mask | *flags;
}

/* LUN_ALERT_FOUND: the alert pose, then a chase (motion flag 0x100) of chaseDuration frames
 * toward the player. */
void Lun_AlertStartChase(struct ChaseActor *actor)
{
    if (TakeFlag(&actor->base.stateEntered)) {
        struct Lun *lun = actor->base.context;
        SceneActorChase_SetControl(actor, Lun_UpdateAlertPose, LUN_CONTROL_ALERT);
        Lun_AddMotionFlags(actor, 0x100);
        lun->chaseTimer = lun->chaseDuration;
    }
    if (actor->base.stepDone)
        Lun_BeginCurveTo(actor, &gPlayers[0]->body.position);
    else
        actor->base.stateTimer++;
}

/* LUN_ALERT_LOST: after 60 frames heads for a random route point. */
void Lun_AlertWanderAway(struct ChaseActor *actor)
{
    struct Lun *lun = actor->base.context;
    struct ContactPosition destination;
    struct ContactPosition *target, *endpoint;
    struct ContactPosition *position;

    if (actor->base.stateEntered)
        actor->base.stateEntered = 0;
    if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque))
        return;
    if ((s32)actor->base.stateTimer > 60) {
        struct SceneActorRouteCursor *route;

        route = &lun->route.cursor;
        Lun_SelectRandomRouteEntry(route);
        target = &destination;
        target->x = route->point->x;
        target->z = route->point->z;
        {
            s32 cellX = target->x >> 8, cellZ = target->z >> 8;
            endpoint = target;
            target->y = Chase_HeightAt(Chase_CellIndex(cellX, cellZ), target);
        }

        Lun_SetCurveEndpoints(actor, endpoint);
        Lun_StepCurve(actor);
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, LUN_ACTION_TURN);
        position = &actor->base.body.position;
        target = &destination;
        target->x -= position->x;
        endpoint->y -= position->y;
        endpoint->z -= position->z;

        actor->base.nextDirection = Math_Atan2(target->x, endpoint->z);
        ZeroFill8(&lun->driftMotion);
    } else
        actor->base.stateTimer++;
}

static void *sLunAlertHandlers[] = {
    [LUN_ALERT_FOUND] = Lun_AlertStartChase,
    [LUN_ALERT_LOST] = Lun_AlertWanderAway,
};

void Lun_InstallAlertTable(struct ChaseActor *actor)
{
    actor->base.alertCallbacks = sLunAlertHandlers;
}

static inline void Lun_OrMotionFlags(struct RoomActor *actor, u16 mask)
{
    actor->motionFlags = mask | actor->motionFlags;
}

/* onContact: the hit sound, then the knockback (onReaction, Lun_UpdateHitKnockback) in
 * state 3 with the hover off. */
s32 Lun_OnHit(struct RoomActor *actor)
{
    if (!actor->reactionSoundVariant)
        Sound_PlaySong(0x211);
    else
        Sound_PlaySong(0x13E);
    if (actor->hitReactionFlags & 0x40000)
        Lun_OrMotionFlags(actor, 0x20);
    {
        SceneActorChase_SetControl(actor, actor->onReaction, 0x12);
        SceneActorChase_SetState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
        SceneActorChase_AndWordFlags(&actor->statusFlags, 0xFEFFFFFF);
        SceneActorPlacement_ClearFlags(&actor->reactionFlags, 0xFFFFF636);
    }
    return 1;
}

u32 Lun_UpdateHoverAndChase(struct ChaseActor *);

void SceneActorControl_DispatchControl(void *);

u32 Lun_UpdateTerrainBounce(struct ChaseActor *);

u32 Lun_OnUpdate(struct ChaseActor *actor)
{
    Lun_UpdateHoverAndChase(actor);
    Callback_InvokeActor(actor, actor->base.stateCallbacks[actor->base.state]);
    SceneActorControl_DispatchControl(actor);
    Lun_UpdateTerrainBounce(actor);
    return 1;
}

s32 SceneActor_UpdateActiveCallbacks(void *);

s32 Lun_Update(void *object)
{
    struct RoomActor *actor = object;
    struct SceneActorChaseTracking *tracking = &actor->tracking;
    struct SceneActorChasePlayer *player = (void *)gPlayers[0];

    tracking->target = &player->target;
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

u32 Lun_Destroy(struct ChaseActor *actor)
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

typedef void (*MonsterInitCommandHandler)(void *actor, const u16 *command);

void *Heap_Alloc(s32 size); /* first-fit allocation from gHeapHead; NULL on failure */

void Memory_Clear(void *dst, s32 bytes); /* zero fill (bytes, then CpuSet words) */

void SceneActorRegistry_SetObjectContext(void *, void *, s32, s32);

void Lun_InitProfile(struct ChaseActor *actor);

u32 Lun_OnUpdate(struct ChaseActor *actor);

u32 Lun_GetCurveSpeed(void *);

void Lun_TurnTowardNextDirection(struct ChaseActor *actor);

void Lun_ReadSpawnScript(void *);

void Lun_UpdateDriftPose(struct RoomActor *actor);

void Lun_UpdateHoverPose(struct RoomActor *actor);

void Lun_UpdateHitKnockback(struct ChaseActor *a, s32 frame);

void Lun_UpdateDefeat(struct ChaseActor *actor);

void SceneActorReaction_OnEnemyDefault(void);

void SceneActorReaction_ResolveDamage(void);

s32 Lun_OnHit(struct RoomActor *s);

void SceneActorReaction_SinkAndRemove(void);

void Lun_ResetRoute(struct ChaseActor *actor);

void Lun_StartOrRenewChase(struct ChaseActor *s);

u32 Lun_CheckPlayerInReach(struct ChaseActor *actor);

void SceneActorScript_OnCommand(void *actor, const u16 *command);

s32 Lun_Update(void *object);

u32 Lun_Destroy(struct ChaseActor *s);

void AnimData_SelectPaletteBank(void *, s32);

void Lun_InitColliders(struct ChaseActor *a);

void SceneActorPlacement_HideActor(void *, s32);

void SceneActorAnimation_SelectDirectionalEntry(struct RoomActor *, s32);

s32 Anim_Step(void *, void *);

void SceneActorBehavior_InstallCallbackTables(void *);

void Lun_InstallActionTable(struct ChaseActor *actor);

void Lun_InstallBehaviorTable(struct ChaseActor *actor);

void SceneActorControl_SetStoredMotionCallbacks(void *);

void SceneActorControl_RestartPositionCurve(struct ChaseActor *);

void ActorShadow_Disable(void *);

void SceneActorBehavior_InitializeShadow(void *);

void SceneActorTerrain_ReadScriptParameters(void *);

u8 SceneActorRegistry_LinkActor(void *);

void SceneActorControl_RestoreInactiveDefaults(struct ChaseActor *);
void SceneActorPlacement_ShowActor(struct ChaseActor *, s32);
void SceneActorPlacement_ResumeResetControl(struct RoomActor *);
void SceneActorScript_ApplyRouteStartCommand(struct ChaseActor *, const u16 *);
void SceneActorScript_ApplyTargetResetCommand(struct ChaseActor *, const u8 *);
static void (*sLunScriptCommands[])() = {
    SceneActorControl_RestoreInactiveDefaults,
    SceneActorPlacement_HideActor,
    SceneActorPlacement_ShowActor,
    SceneActorPlacement_ResumeResetControl,
    SceneActorScript_ApplyRouteStartCommand,
    SceneActorScript_ApplyTargetResetCommand,
    Lun_ScriptThrowOff,
};

extern MonsterInitCommandHandler gMonsterBaseScriptCommands[];

u32 Route_GetCurrentPointFacing(void *);

void Lun_InstallAlertTable(struct ChaseActor *actor);

static inline void MonsterInit_InitializeBody(struct ChaseActor *actor)
{
    struct SceneActorBody *body = &actor->base.body;
    struct ContactPosition origin;
    s32 mode, attachmentRestart, attachmentLimit, restart;
    s32 initialHealth, scriptVariant;
    actor->base.behaviorFlags = 0;
    actor->base.statusFlags = 0;
    actor->base.enabled = 0;
    actor->base.bounceTenths = 8;
    actor->base.placementFlags = Script_GetKeywordValue('M', 0);
    ZeroFill8(&origin);
    mode = Script_GetKeywordValue('N', 0);

    MonsterInit_ReadTargeting(&MonsterInit_ReadAttacks(actor)->base.tracking);

    if (Script_SeekToKeyword('l')) {
        attachmentLimit = MonsterInit_ReadWord(0x12C);
        attachmentRestart = MonsterInit_ReadWord(0x12C);
    } else {
        attachmentLimit = 0;
        attachmentRestart = 0;
    }

    if (Script_GetKeywordValue('b', 0))
        MonsterInit_SetStatusFlags(actor, 0x200);
    actor->base.findScript = (u16)Script_GetKeywordValue('F', 0);
    actor->base.scriptId = (u16)Script_GetKeywordValue('R', 0);

    if (Script_SeekToKeyword('A')) {
        actor->base.defaultHealth = MonsterInit_ReadHalfword(0);
        actor->base.bodyPower = MonsterInit_ReadByte(0);
        actor->base.defense = MonsterInit_ReadByte(0);
        actor->base.contactReward = MonsterInit_ReadByte(0);
        actor->base.bodyAttributes = MonsterInit_ReadHalfword(0);
        actor->base.bodyWeakness = MonsterInit_ReadHalfword(0);
    }

    initialHealth = MonsterInit_GetInitialHealth(actor);
    restart = attachmentRestart;
    actor->base.motionFlags = 0;
    actor->base.target = SceneActorControl_OnIdle;
    actor->base.controlEntered = 1;
    actor->base.stepDone = 0;
    actor->base.health = MonsterInit_ClampHealth(initialHealth);
    actor->base.attachmentTimer = 0;
    if (restart <= 0)
        restart = attachmentLimit;
    actor->base.attachmentLimit = attachmentLimit;
    actor->base.attachmentRestart = restart;
    actor->base.regionId = 0;

    if (Script_SeekToKeyword('X')) {
        actor->base.experience = MonsterInit_ReadWord(0);
        actor->base.fieldA1 = MonsterInit_ReadByte(0);
    }
    MonsterInit_WriteHalfword(&actor->base.hudKind, Script_GetKeywordValue('K', 2));
    scriptVariant = (s16)Script_GetKeywordValue('V', -1);
    if ((s16)scriptVariant < 0)
        scriptVariant = 0xFFFF;
    MonsterInit_WriteHalfword(&actor->base.hudLabel, scriptVariant);
    if (Script_GetKeywordValue('H', 0))
        MonsterInit_SetStatusFlags(actor, 0x800);

    SceneBody_Init(body, mode, &origin, 0, 4, actor);
    SceneBody_SetSprite(body, actor->base.drawableKind ? 0 : actor->base.drawable);
    SceneBody_SetMovementProbe(body, actor->base.movementProbe, 0x40, 0x40);
}

/* Keyword 'C' is the variant (LunVariant); each has its own palette after base. */
static inline void Lun_ReadPalette(struct ChaseActor *actor, u16 base, u16 alternate)
{
    s32 palette;
    actor->base.paletteOffset = Script_GetKeywordValue('C', 0);
    actor->base.basePaletteBank = base;
    actor->base.paletteAlternateBank = alternate;
    MonsterInit_SetAlternatePaletteOffset(actor, MonsterInit_GetPaletteOffset(actor) + 0x91);
    palette = MonsterInit_GetPaletteBase(actor) + MonsterInit_GetPaletteOffset(actor);
    if (MonsterInit_GetDrawableKind(actor) == 0)
        AnimData_SelectPaletteBank(
            &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->graphics,
            palette);
    else
        ((struct SceneActorRegistryTileDrawable *)actor->base.drawable)->palette =
            gPaletteBankData + (palette << 5);
    if (MonsterInit_GetDrawableKind(actor) == 1)
        MonsterInit_SetWidgetPalette(
            &((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile,
            SceneActorRegistry_GetTotalLinks() - 0x5FFF);
}

static inline void MonsterInit_InstallPrimary(struct ChaseActor *actor, void *cb0,
                                              u32 (*cb1)(void *), void *cb2, void *cb3, void *cb4,
                                              void *hidden, void *cb5, void *cb6,
                                              void *defaultReaction, void *targetQuery,
                                              void *damage, void *contact)
{
    MonsterInit_SetBehaviorFlags(actor, 0x2000);
    actor->base.onUpdate = cb0;
    MonsterInit_WriteAnimationQuery(&actor->base.animationQuery.word, cb1);
    actor->base.onEntry = cb2;
    actor->base.onAlternateEntry = cb3;
    actor->base.onStanding = cb4;
    actor->base.onReaction = cb5;
    actor->base.onDefeat = cb6;
    actor->base.onHidden = hidden;
    actor->base.defaultReaction = defaultReaction;
    MonsterInit_WriteCallback(&actor->base.contactQuery.opaque, 0);
    MonsterInit_WriteCommandTable(&actor->base.commandTable.handlers, gMonsterBaseScriptCommands);
    actor->base.routeReset = 0;
    actor->base.targetQuery = targetQuery;
    actor->base.sinkCallback = SceneActorReaction_SinkAndRemove;
    actor->base.onDamage = damage;
    actor->base.onContact = contact;
    actor->base.onLanding = 0;
    MonsterInit_ClearMotion(actor);
}

static inline void Lun_InstallCompletionCallbacks(struct ChaseActor *actor)
{
    actor->base.onMessage = SceneActorScript_OnCommand;
    actor->base.update = Lun_Update;
    actor->base.destroy = (SceneActorResultCallback)Lun_Destroy;
}

static inline void Lun_InstallRoutes(struct ChaseActor *actor)
{
    MonsterInit_WriteCommandTable(&actor->base.commandTable.handlers, sLunScriptCommands);
    actor->base.routeReset = Lun_ResetRoute;
    actor->base.reactionGate = Lun_StartOrRenewChase;
    MonsterInit_WriteCallback(&actor->base.contactQuery.opaque, Lun_CheckPlayerInReach);
}

static inline u32 Lun_ReadRoute(struct ChaseActor *actor, struct Lun *lun,
                                struct SceneActorRegistryRoute *route)
{
    struct ContactPosition point;
    route->activeBranch = 0;
    if (Script_SeekToKeyword('r')) {
        s32 pointId;
        route->routeId = MonsterInit_ReadWord(0);
        route->parameterB = 0;
        pointId = MonsterInit_ReadWord(0);
        route->pointId = pointId;
        route->currentPoint = pointId;
        route->branches[MonsterInit_RouteActiveBranch(route)] = route->routeId;
        route->branches[MonsterInit_RouteAlternateBranch(route)] =
            Script_GetPc() ? Script_GetValue() : MonsterInit_RouteId(route);
        Path_GetPointPositionById(&point, MonsterInit_RouteId(route),
                                  MonsterInit_RoutePointId(route));
        actor->base.terrainCell = MonsterInit_CellIndex(&point);
        point.y = actor->base.groundHeight =
            MonsterInit_TerrainHeight(MonsterInit_GetTerrainCell(actor), &point);
        MonsterInit_BeginRoute(&actor->base.body, route);
        return 1;
    } else {
        route->routeId = 0;
        route->parameterB = 0;
        route->pointId = 0;
        route->currentPoint = 0;
        lun->route.registry.branches[MonsterInit_RouteActiveBranch(route)] = 0;
        lun->route.registry.branches[MonsterInit_RouteAlternateBranch(route)] = 0;
    }
    return 0;
}

static inline void Lun_ReadPosition(struct ChaseActor *actor, struct Lun *lun)
{
    if (Script_SeekToKeyword('p')) {
        s32 ground;
        actor->base.body.position.x = MonsterInit_ReadHalfword(0);
        actor->base.body.position.y = MonsterInit_ReadHalfword(0);
        actor->base.body.position.z = MonsterInit_ReadHalfword(0);
        actor->base.terrainCell = MonsterInit_CellIndex(&actor->base.body.position);
        ground = MonsterInit_TerrainHeight(MonsterInit_GetTerrainCell(actor),
                                           &actor->base.body.position);
        actor->base.groundHeight = ground;
        lun->spawnGroundHeight = ground;
        MonsterInit_DrawablePosition(actor);
    }
}

s32 Lun_Init(void *object)
{
    struct Lun *lun = object;
    struct ChaseActor *actor = object;
    struct ContactPosition origin;
    u32 hidden;
    lun->flags = 0;
    SceneActorRegistry_SetObjectContext(actor, actor, 0, 0);
    MonsterInit_SetCategory(actor, MONSTER_CATEGORY_LUN);
    Lun_InitProfile(actor);
    if (actor->base.drawableKind == 0) {
        u8 *heap;
        actor->base.drawable = Heap_Alloc(0x5C);
        Memory_Clear(actor->base.drawable, 0x5C);
        heap = MonsterInit_Drawable(actor);
        MonsterInit_InitializeSprite(heap, 0xD28E, 0x9607);
        if (actor->base.category == MONSTER_CATEGORY_LUN || actor->base.category == 0x17)
            heap[7] = 1;
        actor->base.body.direction = 0;
    } else {
        u8 *heap;
        void *resource;
        actor->base.drawable = Heap_Alloc(0x80);
        Memory_Clear(actor->base.drawable, 0x80);
        heap = MonsterInit_Drawable(actor);
        ZeroFill8(&origin);
        resource = ScriptProc_Start(0xCB05, 0xD28E);
        *(struct DisplayResourceHeader *)heap = *(struct DisplayResourceHeader *)resource;
        ResourceHeader_Relocate(heap, resource);
        AnimSprite_InitLinked(&((struct SceneActorAnimationTileDrawable *)heap)->tile, heap, 0, 0,
                              2, 2, 0x3C, &origin);
        actor->base.animationIndex = 0xFF;
    }
    MonsterInit_InitializeBody(actor);
    {
        struct SceneActorRegistryRoute *route = &lun->route.registry;
        if (Lun_ReadRoute(actor, lun, route)) {
            MonsterInit_SnapToRoute(&actor->base.body.position, route);
            MonsterInit_DrawablePosition(actor);
            actor->base.body.direction = Route_GetCurrentPointFacing(route);
        }
    }
    Lun_ReadPosition(actor, lun);
    /* 'P': drain or build-up period in frames, then the facing changes that shake it off. */
    if (Script_SeekToKeyword('P')) {
        lun->drainPeriod = MonsterInit_ReadByte(0);
        lun->shakeOffTurns = MonsterInit_ReadByte(0);
    }
    /* The first value of 'l', which MonsterInit_InitializeBody also reads as attachmentLimit. */
    lun->chaseDuration = Script_GetKeywordValue('l', 0);
    Lun_ReadPalette(actor, 0x8C, 0x192);

    Lun_InitColliders(actor);
    MonsterInit_InstallPrimary(actor, Lun_OnUpdate, Lun_GetCurveSpeed, Lun_TurnTowardNextDirection,
                               Lun_UpdateDriftPose, Lun_UpdateHoverPose, 0, Lun_UpdateHitKnockback,
                               Lun_UpdateDefeat, SceneActorReaction_OnEnemyDefault, 0,
                               SceneActorReaction_ResolveDamage, Lun_OnHit);
    Lun_InstallRoutes(actor);
    MonsterInit_SetMotionFlags(actor, 0x60);
    MonsterInit_SetBehaviorFlags(actor, 0x200);
    MonsterInit_SetStatusFlags(actor, 0x02100400);
    if (MonsterInit_GetPaletteOffset(actor) != 0)
        MonsterInit_SetStatusFlags(actor, 8);
    SceneActorBehavior_InitializeShadow(actor);
    SceneActorTerrain_ReadScriptParameters(actor);
    hidden = 0;
    if (MonsterInit_TestMotionFlags(actor, 4)) {
        MonsterInit_SetStatusFlags(actor, 0x2000);
        hidden = 1;
    }
    if (hidden != 1) {
        MonsterInit_SetState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, LUN_ACTION_WAIT);
        SceneActorChase_SetControl(actor, MonsterInit_GetStandingControl(actor), 0);
    }
    MonsterInit_InitializeRegion(actor);
    if (MonsterInit_TestMotionFlags(actor, 0x40))
        MonsterInit_MaskColliderFlags(&actor->base.colliderA, ~0x100);
    if (Script_GetKeywordValue('S', 0) != 0 || !MonsterInit_IsInCurrentRegion(actor))
        SceneActorPlacement_HideActor(actor, 0);
    SceneActorAnimation_SelectDirectionalEntry(actor, LUN_ANIMATION_HOVER);
    if (actor->base.drawableKind == 0)
        DisplaySequence_Step(actor->base.drawable);
    else
        Anim_Step(&((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile,
                  actor->base.drawable);
    MonsterInit_ClearReceiver(actor);
    SceneActorBehavior_InstallCallbackTables(actor);
    Lun_InstallActionTable(actor);
    Lun_InstallBehaviorTable(actor);
    Lun_InstallAlertTable(actor);
    actor->base.bounceTenths = 2;
    MonsterInit_SaveControl(MonsterInit_SavedControlOf(actor), actor);
    Lun_InstallCompletionCallbacks(actor);
    if (!SceneActorRegistry_LinkActor(actor))
        return -1;
    return 0;
}

s32 Lun_Init(void *);

void Lun_Create(void)
{
    void *lun = Heap_Alloc(sizeof(struct Lun));
    if (lun != 0) {
        Memory_Clear(lun, sizeof(struct Lun));
        if (Lun_Init(lun) < 0) {
            Lun_Destroy(lun);
            Heap_Free(lun);
        }
    }
}
