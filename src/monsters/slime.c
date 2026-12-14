#include "engine/word_flags.h"
#include "scene/motion/scene_actor_availability.h"
#include "scene/collision/contact_actor.h"
#include "engine/math/math_shift.h"
#include "scene/motion/scene_actor_displacement.h"
#include "scene/motion/scene_actor_stagger.h"
#include "scene/motion/scene_actor_chase.h"
#include "monsters/centipede_spread.h"
#include "monsters/slime.h"
#include "scene/motion/scene_actor_turn.h"
#include "scene/actor/scene_actor_visibility.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "scene/actor/scene_actor_registry.h"
#include "scene/actor/scene_actor_behavior.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "script/script_utility.h"
#include "scene/actor/scene_actor_reset.h"
#include "scene/actor/scene_actor_control_motion.h"
#include "npc/manager/scene_actor_animation.h"
#include "engine/video/display_sequence_inline.h"
#include "scene/motion/scene_actor_chase_reaction.h"
#include "scene/collision/scene_actor_contact_response.h"
#include "scene/motion/scene_actor_terrain.h"
#include "engine/engine_globals.h"
#include "scene/motion/scene_actor_motion.h"
#include "player/player.h"
#include "scene/actor/scene_actor_state.h"
#include "scene/collision/scene_body_api.h"
#include "engine/video/render.h"
#include "monsters/scene_actor_init_group.h"
#include "monsters/scene_actor_init_graphics.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "monsters/ghoul_disc.h"
#include "engine/math/monster_particle_random.h"

typedef char SlimeSizeCheck[sizeof(struct Slime) == 0x40C ? 1 : -1];

void Slime_ApplyBodyHit(struct ContactCollider *target, struct ContactCollider *info,
                        struct ChaseActor *actor)
{
    if (!SceneActor_ActionsBlocked(actor)) {
        switch (info->contactFlags) {
            case 1:
                if (!SceneActor_ActionsBlocked(actor) && (info->contactFlags & 0xF)) {
                    actor->base.spottedObjectId = info->collisionId;
                    {
                        u32 *field = &actor->base.statusFlags;
                        u32 mask = ~ROOM_ACTOR_STATUS_INTERACTING;
                        *field &= mask;
                    }
                }
                if (actor->base.paletteOffset == SLIME_COLOR_GRAY) {
                    target->reactionFlags = Slime_RollGrayHitFlags(actor);
                }
        }
    }
}

/* The body collider's contact callback. A puzzle block's step collider (flag 0x800) pushes the
 * Slime one cell along the push axis, or crushes it when that cell is at another height. */

void SceneActorBehavior_ApplyContactReaction(struct SceneActorBehaviorContactView *,
                                             struct SceneActorBehaviorContactView *,
                                             struct RoomActor *);

static inline void Slime_AddPositions(struct ContactPosition *out, struct ContactPosition *a,
                                      struct ContactPosition *b)
{
    out->x = b->x + a->x;
    out->y = b->y + a->y;
    out->z = b->z + a->z;
}

static inline s32 Slime_QuarterDirectionForContact(s32 angle)
{
    return angle >= 0 ? angle >> 6 : -(-angle >> 6);
}

static inline u32 Slime_ContactFlags(struct ContactCollider *contact, u32 mask)
{
    return contact->flags & mask;
}

void Slime_ResolveBodyContact(struct ContactCollider *contact, void *other,
                              struct ChaseActor *actor)
{
    struct ContactPosition next, displacement, center, fromContact, adjusted;
    s32 angle;
    struct ChaseActor *checkActor = actor;
    if (SceneActor_ActionsBlocked(checkActor))
        return;

    if (Slime_ContactFlags(contact, 0x800)) {
        Slime_AddPositions(&next, &actor->base.body.position, &actor->base.body.motion);
        SceneActorTerrain_Subtract(&displacement, (void *)&contact->x, &next);
        SceneActorTerrain_GetCenter(actor->base.terrainCell, &center);
        SceneActorTerrain_Subtract(&fromContact, &center, (void *)&contact->x);
        angle = Slime_QuarterDirectionForContact(Math_Atan2(fromContact.x, fromContact.z) + 32);
        switch (angle) {
            case 0:
                displacement.x += 0xC0;
                displacement.z = angle;
                break;
            case 1:
                displacement.x = 0;
                displacement.z += 0xC0;
                break;
            case 2:
                displacement.x -= 0xC0;
                displacement.z = 0;
                break;
            case 3:
                displacement.x = 0;
                displacement.z -= 0xC0;
                break;
        }
        Slime_AddPositions(&adjusted, &actor->base.body.position, &displacement);
        {
            s32 cell = SceneActorChase_CellAt(&adjusted);
            if (actor->base.groundHeight != (SceneActorTerrain_GetCell(cell)->shapeAndHeight & 15)
                                                << 8)
                Slime_TakeCrushHit(actor);
            else {
                actor->base.body.position.x += displacement.x;
                actor->base.body.position.z += displacement.z;
                actor->base.body.motion.x = 0;
                actor->base.body.motion.z = 0;
            }
        }
    } else
        SceneActorBehavior_ApplyContactReaction((void *)contact, other, (void *)checkActor);
}

void Slime_ResetAnimation(struct ChaseActor *actor)
{
    if (actor->base.controlEntered != 0)
        actor->base.controlEntered = 0;
    SceneActorAnimation_SelectProfileEntry((void *)actor, 1);
}

void Slime_PlayIdleLoop(struct ChaseActor *actor)
{
    struct SceneActorAnimationSequenceDrawable *drawable;
    if (SceneActorReaction_TakePrepared(actor)) {
        SceneActorAnimation_SelectProfileEntry(&actor->base, 1);
        actor->base.animationDurationScale = 0x40;
        drawable = actor->base.drawable;
        Anim_SetDurationScale(&drawable->sequence, 0x40);
    }
    if (actor->base.restart) {
        s32 roll;
        roll = ParticleRandom_ReadDirectSample((const u16 *)RANDOM_TABLE_ADDR) & 31;
        if (roll <= 23)
            SceneActorChase_SetControl(actor, Slime_Jiggle, SLIME_CONTROL_STAND);
        else
            SceneActorChase_SetControl(actor, Slime_PlayIdleLoop, SLIME_CONTROL_IDLE_LOOP);
    }
}

void Slime_Jiggle(struct ChaseActor *actor)
{
    if (SceneActorReaction_TakePrepared(actor)) {
        actor->base.animationDurationScale = 0x40;
        Anim_SetDurationScale(
            &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence, 0x40);
        SceneActorAnimation_SelectProfileEntry((void *)actor, 0x10);
    }
    {
        u32 index;
        s32 roll;
        index = (gRandomIndex + 1) & 0x3ff;
        gRandomIndex = index;
        roll = *(u8 *)(index * 2 + RANDOM_TABLE_ADDR);
        if (roll <= 7) {
            u32 mask = SLIME_REQUEST_SMALL_SHAKE;
            mask |= actor->base.reactionFlags;
            actor->base.reactionFlags = mask;
        } else if (roll <= 13) {
            u32 mask = SLIME_REQUEST_SHAKE;
            mask |= actor->base.reactionFlags;
            actor->base.reactionFlags = mask;
        }
    }
}

void Slime_BeginWait(struct ChaseActor *actor)
{
    struct SceneActorAnimationSequenceDrawable *drawable;
    if (SceneActorReaction_TakePrepared(actor)) {
        SceneActorAnimation_SelectProfileEntry(&actor->base, 0x11);
        actor->base.animationDurationScale = 0x40;
        drawable = actor->base.drawable;
        Anim_SetDurationScale(&drawable->sequence, 0x40);
    }
    if (actor->base.restart)
        SceneActorChase_SetControl(actor, Slime_PlayWaitAtRandomSpeed, SLIME_CONTROL_WAIT_LOOP);
}

void Slime_EndWait(struct ChaseActor *actor)
{
    struct SceneActorAnimationSequenceDrawable *drawable;
    if (SceneActorReaction_TakePrepared(actor)) {
        SceneActorAnimation_SelectProfileEntry(&actor->base, 0x12);
        actor->base.animationDurationScale = 0x40;
        drawable = actor->base.drawable;
        Anim_SetDurationScale(&drawable->sequence, 0x40);
    }
    if (actor->base.restart) {
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, SLIME_ACTION_STAND);
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, SLIME_CONTROL_IDLE);
    }
}

/* The wait (Slime_OnInterrupt): Slime_BeginWait, then Slime_PlayWaitAtRandomSpeed,
 * Slime_PlayWaitAnimation and Slime_HoldWait in a loop until Slime_EndWait. */

static inline void Slime_SelectWaitAnimation(struct RoomActor *actor, s32 index, u32 variant,
                                             u32 inputFlags)
{
    struct SceneActorProfileEntry *entry =
        SceneActorProfiles_GetEntryAddress(actor->profileId, actor->profileMode, index);
    u32 selection = entry->value;
    u32 flags = inputFlags;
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
        Anim_SetSequence(&drawable->sequence, (void *)drawable->resource, selection, variant,
                         flags);
        restart = &actor->restart;
    } else {
        struct AnimSprite *tile =
            &((struct SceneActorAnimationTileDrawable *)actor->drawable)->tile;
        u8 *selectionAddress;
        u32 previous;
        u8 *savedSelection;
        selection += variant;
        selectionAddress = &actor->animationIndex;
        previous = *selectionAddress;
        savedSelection = selectionAddress;
        restart = &actor->restart;
        if (!force && previous == selection && !*restart) {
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
                              actor->drawable, (u16)selection, 2, mode);
            {
                u8 playbackFlags = flags;
                if (playbackFlags & 1)
                    tile->flags |= 4;
                else
                    tile->flags &= ~4;
            }
        }
    }
    *restart = 0;
}

void Slime_PlayWaitAtRandomSpeed(struct ChaseActor *actor)
{
    struct SceneActorAnimationSequenceDrawable *drawable;
    if (SceneActorReaction_TakePrepared(actor)) {
        /* concession-ok(dead-code): the general profile-animation routine is called with no flags here, so its force and playback-flag arms go unused. */
        Slime_SelectWaitAnimation(&actor->base, 15, 0, 0);
        actor->base.animationDurationScale =
            ParticleRandom_ReadDirectSample((const u16 *)RANDOM_TABLE_ADDR) & 63;
        if (!actor->base.animationDurationScale)
            actor->base.animationDurationScale = 64;
        drawable = actor->base.drawable;
        Anim_SetDurationScale(&drawable->sequence, actor->base.animationDurationScale);
    }
    if (actor->base.restart)
        SceneActorChase_SetControl(actor, Slime_PlayWaitAnimation, SLIME_CONTROL_WAIT_PLAY);
}

void Slime_PlayWaitAnimation(struct ChaseActor *actor)
{
    if (SceneActorReaction_TakePrepared(actor))
        SceneActorTurn_SelectProfileAnimation((void *)actor, 15, 1, 0);
    if (actor->base.restart)
        SceneActorChase_SetControl(actor, Slime_HoldWait, SLIME_CONTROL_WAIT_HOLD);
}

void Slime_HoldWait(struct ChaseActor *actor)
{
    struct Slime *context = actor->base.context;
    if (SceneActorReaction_TakePrepared(actor)) {
        context->waitTimer =
            (ParticleRandom_ReadDirectSample((const u16 *)RANDOM_TABLE_ADDR) & 63) + 0x40;
    }
    if (context->waitTimer)
        context->waitTimer--;
    else if (actor->base.restart)
        SceneActorChase_SetControl(actor, Slime_PlayWaitAtRandomSpeed, SLIME_CONTROL_WAIT_LOOP);
}

void Anim_SetDurationScale(void *, u32);

void Slime_EndIdleLoop(struct ChaseActor *actor)
{
    struct SceneActorAnimationSequenceDrawable *drawable;
    if (SceneActorReaction_TakePrepared(actor)) {
        SceneActorAnimation_SelectProfileEntry(&actor->base, 0xe);
        drawable = actor->base.drawable;
        Anim_SetDurationScale(&drawable->sequence, 0x40);
    }
    if (actor->base.restart != 0) {
        s32 roll;
        roll = ParticleRandom_ReadDirectSample((const u16 *)RANDOM_TABLE_ADDR) & 0x1f;
        if (roll <= 0x17)
            SceneActorChase_SetControl(actor, Slime_Jiggle, SLIME_CONTROL_STAND);
        else
            SceneActorChase_SetControl(actor, Slime_PlayIdleLoop, SLIME_CONTROL_IDLE_LOOP);
    }
}

void Slime_OnUnusedControlEvent(void)
{
}

/* onReaction: slides out the knockback at a quarter of the push, then wanders when weakened
 * or goes back to standing. */

static inline u8 Slime_HasContextFlag(struct Slime *p, u32 mask)
{
    if (p->flags & mask)
        return 1;
    return 0;
}

static inline void Slime_ClearReactions(struct ChaseActor *actor, u32 bits)
{
    actor->base.reactionFlags &= ~bits;
}

static inline void Slime_ReturnToIdle(struct ChaseActor *actor)
{
    SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, SLIME_CONTROL_IDLE);
    SceneActorChase_SetBehavior(actor, SLIME_ACTION_WANDER);
    Slime_ClearReactions(actor, SLIME_REQUESTS_PURSUIT);
}

void Slime_UpdateKnockback(struct ChaseActor *actor)
{
    struct Slime *context = actor->base.context;
    struct DisplaySequenceState *sequence =
        &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence;
    if (SceneActorReaction_TakePrepared(actor)) {
        actor->base.secondaryMotion.x =
            SceneActorDisplacement_Quarter(actor->base.secondaryMotion.x);
        actor->base.secondaryMotion.z =
            SceneActorDisplacement_Quarter(actor->base.secondaryMotion.z);
        SceneActorAnimation_SelectProfileEntry(&actor->base, 3);
        SceneActorStagger_ResetMotion(actor);
    }
    SceneActorStagger_EnableMovementEffects(actor);
    if (!SceneActorDisplacement_Step(&actor->base)) {
        sequence->elapsed = 0;
    } else if (actor->base.restart) {
        actor->base.stepDone = 1;
        ActorStatus_ClearMotionFlags(actor, 0x20);
        SceneActorChase_ClearBehaviorFlags(actor, 0x80);
        if (actor->base.health < context->halfHealth ||
            Slime_HasContextFlag(context, SLIME_FLAG_SPLIT)) {
            Slime_ReturnToIdle(actor);
        } else {
            SceneActorChase_SetControl(actor, Slime_Jiggle, SLIME_CONTROL_STAND);
            SceneActorChase_SetState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, SLIME_ACTION_STAND);
        }
    }
}

void Slime_ShakeBeforeLeap(struct ChaseActor *actor, s32 elapsed)
{
    struct Slime *slime = actor->base.context;
    struct DisplaySequenceState *sequence =
        &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence;
    if (SceneActorReaction_TakePrepared(actor)) {
        slime->launchCharge = 0;
        actor->base.animationDurationScale = 0x40;
        Anim_SetDurationScale(
            &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence, 0x40);
        SceneActorAnimation_SelectProfileEntry(actor, 1);
        SceneActorReaction_EnableMotionFlags(0x100, &actor->base.motionFlags);
    }
    sequence->index = 0;
    sequence->elapsed = 5;
    if (Mod(elapsed, 4) == 0) {
        u32 mask = SLIME_REQUEST_SHAKE;
        mask |= actor->base.reactionFlags;
        actor->base.reactionFlags = mask;
    }
    if (elapsed > 30)
        SceneActorChase_SetControl(actor, Slime_UpdateLeap, SLIME_CONTROL_LEAP);
}

extern s16 gSineTable[];

static inline s32 Shift12(s32 x)
{
    if (x >= 0)
        return x >> 12;
    return -((-x) >> 12);
}

void Slime_UpdateLeap(struct ChaseActor *actor)
{
    struct SceneActorAnimationSequenceDrawable *drawable = actor->base.drawable;
    u32 mask;
    struct DisplaySequenceState *anim = &drawable->sequence;
    if (SceneActorReaction_TakePrepared(actor)) {
        struct ContactPosition *velocity;
        u32 heading;
        s32 speed;
        u8 *headingField;
        actor->base.animationDurationScale = 0x20;
        Anim_SetDurationScale(
            &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence, 0x40);
        headingField = &actor->base.tracking.heading;
        velocity = &actor->base.secondaryMotion;
        heading = *headingField;
        speed = 0x12;
        velocity->x = Shift12(gSineTable[(heading + 0x40) & 0xFF] * speed);
        velocity->y = 0;
        velocity->z = Shift12(gSineTable[heading] * speed);
        actor->base.secondaryMotion.y = 0x28;
        /* The affine renderer uses the palette bytes as signed scales. */
        drawable->sprite.flags |= 2;
        drawable->sprite.palette = 0x40;
        drawable->sprite.paletteVariant = 0x40;
        Sound_PlaySong(0x3C1);
        actor->base.bounceTenths = 0;
    }
    if (anim->index == 3)
        anim->elapsed = 0;
    if (actor->base.secondaryMotion.y > 0) {
        if ((s8)drawable->sprite.paletteVariant <= 0x7E)
            drawable->sprite.paletteVariant += 1;
    } else {
        if ((s8)drawable->sprite.paletteVariant > 0x40)
            drawable->sprite.paletteVariant -= 2;
        if ((s8)drawable->sprite.paletteVariant <= 0x3F)
            drawable->sprite.paletteVariant = 0x40;
    }
    mask = 0x10;
    if (actor->base.statusFlags & mask) {
        SceneActorChase_SetControl(actor, Slime_LandFromLeap, SLIME_CONTROL_LEAP_LAND);
        Slime_EmitScatteredReactionBurst(actor);
        Slime_EmitScatteredReactionBurst(actor);
        Sound_PlaySong(0x3C2);
    }
}

void Slime_LandFromLeap(struct ChaseActor *actor)
{
    struct SceneActorAnimationSequenceDrawable *drawable = actor->base.drawable;
    if (SceneActorReaction_TakePrepared(actor)) {
        drawable->sprite.palette = 0x40;
        drawable->sprite.paletteVariant = 0x40;
        drawable->sprite.flags &= ~2;
        SceneActorChase_ClearMotionFlagComponent(actor, 0x100);
    }
    if (actor->base.restart) {
        actor->base.animationDurationScale = 0x40;
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, SLIME_CONTROL_IDLE);
        SceneActorChase_SetState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, SLIME_ACTION_WANDER);
    }
}

void *Bestiary_GetEntryForActor(u32, u32);

void Bestiary_UnlockEntry(void *);

void SceneActorBehavior_CallDropScript(struct RoomActor *);

void SceneActorPlacement_PlayCategoryEventSound(struct ChaseActor *);

u8 Sprite_BlinkUntilExpired(void *, s32, s32, s32);

void Slime_RunDefeatScript(struct ChaseActor *actor, s32 frame)
{
    s32 values[8];
    struct ScriptUtilityArguments arguments;
    u16 script;
    u32 *stateFlags;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        SceneActorAnimation_SelectProfileEntry((void *)actor, 10);
        SceneActorPlacement_PlayCategoryEventSound(actor);
        Slime_EmitDeathDebris(actor);
        {
            u16 *p = &actor->base.motionFlags;
            u32 mask = ~0x38;
            *p = mask & *p;
        }
    }
    if (SceneActorContact_ReadActorFlags(actor, 0x8000, &stateFlags))
        return;

    if (Sprite_BlinkUntilExpired(actor->base.drawable, frame, 10, 30)) {
        actor->base.stepDone = 1;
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
        if (!(SceneActorChase_QueryMotionFlagComponent(actor, 0x4000)) &&
            (u32)(actor->base.category - 11) > 2)
            Bestiary_UnlockEntry(
                Bestiary_GetEntryForActor(actor->base.category, actor->base.paletteOffset));
        if (!(SceneActorChase_Bits32(stateFlags, 0x400)))
            SceneActorBehavior_CallDropScript((void *)actor);
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, SLIME_CONTROL_IDLE);
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_WITHDRAWN, 0, SCENE_ACTOR_WITHDRAWN_HIDE_OFFSCREEN);
    } else {
        if (SceneActorVisibility_IsHidden(actor))
            ActorShadow_Disable(actor->base.shadow);
        else
            ActorShadow_Enable(actor->base.shadow);
    }
}

void SceneActorBehavior_CallFindScript(u8 *);

void Slime_AlertRunFindScript(struct ChaseActor *actor)
{
    struct Slime *context = actor->base.context;

    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        actor->base.body.direction = actor->base.tracking.heading;
        SceneActorBehavior_CallFindScript((u8 *)actor);
    }
    if (actor->base.stepDone) {
        u32 flag = SLIME_FLAG_FOUND_TARGET;
        flag |= context->flags;
        context->flags = flag;
    } else {
        ++actor->base.stateTimer;
    }
}

static void *sSlimeAltBehaviorHandlers[] = {
    Slime_AlertRunFindScript,
};

void Slime_InstallAlertHandlers(struct ChaseActor *actor)
{
    actor->base.alertCallbacks = sSlimeAltBehaviorHandlers;
}

s32 Math_Atan2(s32, s32);

s32 Callback_InvokeActor(void *, void *);

void Anim_SetFrameDurationScale(void *, u32);

static inline u8 Slime_ApproachWanderTarget(struct ChaseActor *actor,
                                            struct SceneActorMotionSubject *target, s32 speed)
{
    struct SceneActorBody *motion = &actor->base.body;
    s16 dx = target->position.x - motion->position.x;
    s16 dz = target->position.z - motion->position.z;
    if ((dx < 0 ? -dx : dx) <= 32 && (dz < 0 ? -dz : dz) <= 32)
        return 1;
    if (dx || dz) {
        motion->direction = Math_Atan2(dx, dz);
        motion->motion.x +=
            Math_ShiftTowardZero(gSineTable[(motion->direction + 64) & 255] * speed, 12);
        motion->motion.z += Math_ShiftTowardZero(gSineTable[motion->direction] * speed, 12);
    }
    return 0;
}

static inline void Slime_SetMotionScale(struct ChaseActor *actor)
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

/* Action 2: walks toward wanderTarget (a nearby cell, or the player while chasing) and picks a
 * new cell on arrival. */

void Slime_Wander(struct ChaseActor *actor)
{
    struct Slime *context = actor->base.context;
    s32 speed;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        Slime_SelectWanderTarget(actor, actor->base.body.direction);
        actor->base.animationDurationScale = 0x40;
        return;
    }
    Callback_InvokeActor(actor, actor->base.contactQuery.opaque);
    speed = Callback_InvokeActor(actor, actor->base.animationQuery.opaque);
    Slime_SetMotionScale(actor);
    if (Slime_ApproachWanderTarget(actor, &context->wanderTarget, speed))
        Slime_SelectWanderTarget(actor, actor->base.body.direction);
    SceneActorChase_SetActorFlags(actor, 0x2000);
    actor->base.stateTimer++;
}

void Slime_Stand(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeStateEntry(actor))
        SceneActorChase_SetControl(actor, actor->base.onStanding, SLIME_CONTROL_STAND);
    Callback_InvokeActor(actor, actor->base.contactQuery.opaque);
    actor->base.stateTimer++;
}

void Slime_WaitWhileTargetNear(struct ChaseActor *actor)
{
    u8 result;
    if (actor->base.stateEntered)
        actor->base.stateEntered = 0;
    result = Callback_InvokeActor(actor, actor->base.contactQuery.opaque);
    if (!result) {
        SceneActorChase_SetControl(actor, Slime_EndWait, SLIME_CONTROL_WAIT_END);
        SceneActorChase_SetState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 1, 0);
    }
    actor->base.stateTimer++;
}

void SceneActorRoute_UpdateTriggeredWaitPhase(struct ChaseActor *);
void SceneActorRoute_UpdateTimedPhase(struct ChaseActor *);
void SceneActorRoute_UpdateContactRecovery(struct ChaseActor *);
void SceneActorRoute_UpdateReturnEntry(struct ChaseActor *);
void SceneActorRoute_UpdateRouteCompletion(struct ChaseActor *);
void SceneActorControl_UpdateRouteApproach(struct ChaseActor *);
void SceneActorReaction_UpdateRouteRecovery(struct ChaseActor *);
void SceneActorRoute_UpdateDelayedEntry(struct ChaseActor *);
void SceneActorControl_UpdateContactWait(struct ChaseActor *);
void SceneActorReaction_UpdateContactRoute(struct ChaseActor *);
void SceneActorControl_UpdateEntryTransition(struct ChaseActor *);
void SceneActorReaction_UpdateRouteReturn(struct ChaseActor *);
static void *sSlimeActionHandlers[] = {
    Slime_Stand,
    SceneActorRoute_UpdateTriggeredWaitPhase,
    Slime_Wander,
    SceneActorRoute_UpdateTimedPhase,
    NULL,
    SceneActorRoute_UpdateContactRecovery,
    SceneActorRoute_UpdateReturnEntry,
    SceneActorRoute_UpdateRouteCompletion,
    SceneActorControl_UpdateRouteApproach,
    SceneActorReaction_UpdateRouteRecovery,
    SceneActorRoute_UpdateDelayedEntry,
    SceneActorControl_UpdateContactWait,
    SceneActorReaction_UpdateContactRoute,
    SceneActorControl_UpdateEntryTransition,
    SceneActorReaction_UpdateRouteReturn,
    Slime_WaitWhileTargetNear,
};

void Slime_InstallActionHandlers(struct ChaseActor *actor)
{
    actor->base.actionCallbacks = sSlimeActionHandlers;
}

void SceneActorCollision_InitBody(u8 *, struct ContactPackedVector *, struct ContactPackedVector *,
                                  void *, u8 *);

void SceneActorCollision_InitAttack(u8 *, struct ContactPackedVector *,
                                    struct ContactPackedVector *, void *, u32, u8 *);

void Slime_InitColliders(struct ChaseActor *actor)
{
    struct ContactPackedVector size, offset;
    size.x = 0x40;
    size.y = 0x80;
    size.z = 0x40;
    offset.x = 0;
    offset.y = 0x80;
    offset.z = 0;
    SceneActorCollision_InitBody(actor, &size, &offset, Slime_ResolveBodyContact, actor);
    size.x = 0x40;
    size.y = 0x64;
    size.z = 0x40;
    offset.x = 0;
    offset.y = 0x80;
    offset.z = 0;
    SceneActorCollision_InitAttack(actor, &size, &offset, Slime_ApplyBodyHit, 0, actor);
}

// confidence=low: clears context timers, selects idle animation, and advances its first frame.

void Slime_ResetIdlePlayback(struct ChaseActor *actor)
{
    struct Slime *context = actor->base.context;
    context->flags = 0;
    context->launchCharge = 0;
    SceneActorAnimation_SelectDirectionalEntry(actor, 0);
    {
        struct SceneActorControlMotionDrawable *drawable = actor->base.drawable;
        DisplaySequence_StepState(drawable, &drawable->sequence);
    }
}

/* Slime_OnUnusedEvent: Empty function in the Slime implementation; event role is tentative */

void Slime_OnUnusedEvent(void)
{
}

void Slime_InitProfile(struct ChaseActor *actor)
{
    actor->base.profileId = SceneActorProfiles_FindOrAdd(0x16, 0);
}

s32 Mod(s32, s32);

static u16 sSlimeMovePulses[] = {0x0, 0x10, 0x20, 0x14, 0xC, 0x0};

// confidence=low: emits the profile's six-frame movement pulse at animation frame boundaries.

s32 Slime_GetAnimationMovePulse(struct ChaseActor *actor)
{
    struct DisplaySequenceState *sequence =
        &((struct SceneActorControlMotionDrawable *)actor->base.drawable)->sequence;
    s32 result;
    if (sequence->elapsed)
        result = 0;
    else {
        MonsterInit_SetStatusFlags(actor, 0x10000);
        result = Mod(sequence->index, 6);
        result = sSlimeMovePulses[result];
    }
    return result;
}

u8 SceneActorTerrain_CanTraverseCell(u32, u32, u32, u32);

static inline u16 Slime_RandomDirection(void)
{
    u32 index = (gRandomIndex + 1) & 1023;
    gRandomIndex = index;
    index *= 2;
    return *(const u16 *)(RANDOM_TABLE_ADDR + index);
}

static inline s32 Slime_ForwardCell(struct ChaseActor *actor, s32 steps)
{
    s32 cell = actor->base.terrainCell;
    struct ContactPosition *position = &actor->base.body.position;
    struct EngineMap **cachedMapSlot = &gTerrainMap;
    u32 height = SceneActorChase_HeightAt(cell, position);
    u32 shape = SceneActorChase_CellProperties(cell)->attributes >> 4;
    s32 direction = Ghoul_QuarterDirection(actor->base.body.direction + 32) & 3;
    s32 next;
    s32 i;
    struct EngineMap **completionMapSlot;
    switch (direction) {
        case 0:
            next = cell + 1;
            i = 0;
            if (i < steps)
                do {
                    if (!SceneActorTerrain_CanTraverseCell(cell, next, height, shape))
                        break;
                    next++;
                } while (++i < steps);
            return next - 1;
        case 1:
            next = cell + Ghoul_MapWidth(cachedMapSlot);
            i = 0;
            completionMapSlot = &gTerrainMap;
            if (i < steps)
                do {
                    if (!SceneActorTerrain_CanTraverseCell(cell, next, height, shape))
                        goto south;
                    next += Ghoul_MapWidth(cachedMapSlot);
                } while (++i < steps);
            return next - Ghoul_MapWidth(completionMapSlot);
        case 2:
            next = cell - 1;
            i = 0;
            if (i < steps)
                do {
                    if (!SceneActorTerrain_CanTraverseCell(cell, next, height, shape))
                        break;
                    next--;
                } while (++i < steps);
            return next + 1;
        case 3:
            next = cell - Ghoul_MapWidth(cachedMapSlot);
            i = 0;
            completionMapSlot = &gTerrainMap;
            if (i < steps)
                do {
                    if (!SceneActorTerrain_CanTraverseCell(cell, next, height, shape))
                        goto north;
                    next -= Ghoul_MapWidth(cachedMapSlot);
                } while (++i < steps);
            return next + Ghoul_MapWidth(completionMapSlot);
        default:
            goto home;
    }
south:
    return next - Ghoul_MapWidth(cachedMapSlot);
north:
    return next + Ghoul_MapWidth(cachedMapSlot);
home:
    return actor->base.terrainCell;
}

void Slime_SelectWanderTarget(struct ChaseActor *actor, u32 direction)
{
    struct ContactPosition center;
    struct Slime *context = actor->base.context;
    s32 tries, chosen;
    actor->base.body.direction = Slime_RandomDirection();
    for (tries = 0; tries <= 3; tries++) {
        chosen = Slime_ForwardCell(actor, 2);
        if (chosen != actor->base.terrainCell)
            break;
        actor->base.body.direction += 64;
    }
    actor->base.body.direction = direction;
    SceneActorTerrain_GetCenter(chosen, &center);
    context->wanderTarget.position = center;
}

static inline void Slime_RequestReaction(struct ChaseActor *actor, u32 bits)
{
    u32 mask = bits;
    u16 *flags = &actor->base.reactionFlags;
    mask |= *flags;
    *flags = mask;
}

u32 Slime_CheckTargetInReach(struct ChaseActor *actor)
{
    struct Slime *context = actor->base.context;
    s32 dy;
    actor->base.animationDurationScale = 0x40;
    if (!SceneActorChase_TrackingFlags(&actor->base.tracking, 2))
        return 0;
    dy = actor->base.body.position.y -
         ((struct SceneActorChasePlayer *)gPlayers[0])->target.position.y;
    if (dy < 0)
        dy = -dy;
    if (dy > 0x200)
        return 0;
    if (actor->base.tracking.distance > actor->base.tracking.limit)
        return 0;
    if (actor->base.health < context->halfHealth ||
        Slime_HasContextFlag(context, SLIME_FLAG_SPLIT)) {
        Slime_RequestReaction(actor, SLIME_REQUEST_CHASE);
        MonsterInit_SetTargetingFlags(&actor->base.tracking, 0x10);
        actor->base.animationDurationScale = 0x20;
        context->launchCharge++;
    } else {
        Slime_RequestReaction(actor, SLIME_REQUEST_WAIT);
    }
    return 1;
}

void Slime_FollowPlayer(struct ChaseActor *actor)
{
    struct Slime *context = actor->base.context;
    MonsterInit_SetTargetingFlags(&actor->base.tracking, 8);
    context->wanderTarget.position = ((struct SceneActorChasePlayer *)gPlayers[0])->target.position;
    if (context->launchCharge >= context->launchThreshold) {
        SceneActorChase_SetControl(actor, Slime_ShakeBeforeLeap, SLIME_CONTROL_LEAP_SHAKE);
        SceneActorChase_SetState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
    }
}

void Slime_OnInterrupt(struct ChaseActor *actor)
{
    if (actor->base.controlKind != SLIME_CONTROL_WAIT_BEGIN &&
        actor->base.controlKind != SLIME_CONTROL_WAIT_LOOP &&
        actor->base.controlKind != SLIME_CONTROL_WAIT_PLAY &&
        actor->base.controlKind != SLIME_CONTROL_WAIT_HOLD) {
        SceneActorChase_SetControl(actor, Slime_BeginWait, SLIME_CONTROL_WAIT_BEGIN);
        SceneActorChase_SetState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, SLIME_ACTION_WAIT_WHILE_NEAR);
    }
}

void Slime_ReadSplitScript(struct ChaseActor *actor)
{
    struct Slime *context = actor->base.context;
    if (Script_SeekToKeyword('s')) {
        s32 script, parameter;
        if (Script_GetPc())
            script = Script_GetValue();
        else
            script = 0;
        context->splitScript = script;
        if (Script_GetPc())
            parameter = Script_GetValue();
        else
            parameter = 0;
        context->splitParameter = parameter;
    } else {
        context->splitScript = 0;
        context->splitParameter = 0;
    }
}

static inline s32 Slime_ScriptFixed12(s32 n)
{
    return n >= 0 ? n >> 12 : -((-n) >> 12);
}

static inline void Slime_ScriptPolarMotion(struct ContactPosition *out, u32 angle, s32 speed)
{
    out->x = Slime_ScriptFixed12(gSineTable[(angle + 64) & 255] * speed);
    out->y = 0;
    out->z = Slime_ScriptFixed12(gSineTable[angle] * speed);
}

/* Splits the Slime: calls its split script (keyword 's') with position, health, a push away
 * from the hit, color, the script's parameter and the starting health, so the script can
 * spawn the pieces; the Slime itself is marked split and wanders. */

void Slime_Split(struct ChaseActor *actor)
{
    s32 values[10];
    struct ContactPosition vector;
    struct ScriptUtilityArguments args;
    struct Slime *context = actor->base.context;
    u32 flags;
    u16 *reactionFlags;
    u32 mask;
    if (context->splitScript) {
        values[0] = actor->base.body.position.x;
        values[1] = actor->base.body.position.y;
        values[2] = actor->base.body.position.z;
        values[3] = actor->base.health;
        Slime_ScriptPolarMotion(&vector, actor->base.reactionDirection, 12);
        values[4] = vector.x;
        values[5] = 24;
        values[6] = vector.z;
        values[7] = actor->base.paletteOffset;
        values[8] = context->splitParameter;
        values[9] = (u16)actor->base.defaultHealth;
        args.count = 10;
        args.values = values;
        Script_Call(context->splitScript, &args);
        Slime_EmitDeathDebris(actor);
        context->splitScript = 0;
        flags = SLIME_FLAG_SPLIT;
        flags |= context->flags;
        context->flags = flags;
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, SLIME_CONTROL_IDLE);
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, SLIME_ACTION_WANDER);
        reactionFlags = &actor->base.reactionFlags;
        mask = ~SLIME_REQUESTS_PURSUIT;
        *reactionFlags = mask & *reactionFlags;
    }
}

u32 Slime_RollGrayHitFlags(struct ChaseActor *actor)
{
    s32 roll;
    u32 hitFlags;
    if (actor->base.paletteOffset != SLIME_COLOR_GRAY)
        return 0;
    roll = (u8)ParticleRandom_ReadDirectSample((const u16 *)RANDOM_TABLE_ADDR);
    hitFlags = SLIME_GRAY_HIT_FLAGS_RARE;
    if (roll <= 0xb3)
        hitFlags = SLIME_GRAY_HIT_FLAGS_COMMON;
    return hitFlags;
}

/* Three blobs (sprite B96C) thrown in random directions in the Slime's palette, on defeat
 * and on a split. */

void SpriteProjectile_Create(void *, void *, u32, u32, s32, s32, s32, s32, s32, s32, s32, s32, s32,
                             s32, s32);

static inline s32 Slime_DebrisFixed12(s32 x)
{
    if (x >= 0)
        return x >> 12;
    return -((-x) >> 12);
}

static inline u16 Slime_DebrisRandom(void)
{
    const u16 *table = gRandomTable;
    u32 index = (gRandomIndex + 1) & 1023;
    gRandomIndex = index;
    index *= 2;
    return *(const u16 *)((u32)table + index);
}

static inline void Slime_DebrisPolarMotion(s32 angle, struct ContactPosition *v, s32 radius,
                                           u32 mask)
{
    v->x = Slime_DebrisFixed12(gSineTable[(angle + 64) & mask] * radius);
    v->y = 0;
    v->z = Slime_DebrisFixed12(gSineTable[angle & 255] * radius);
}

#define BURST(velocity)                                                                            \
    {                                                                                              \
        u32 mask = 255;                                                                            \
        s32 angle;                                                                                 \
        angle = Slime_DebrisRandom() & 255;                                                        \
        Slime_DebrisPolarMotion(angle, &velocity, (Slime_DebrisRandom() & 15) + 6, mask);          \
    }

static inline void Slime_DebrisPalette(struct ChaseActor *actor, u16 **bank, u16 **offset)
{
    *bank = &actor->base.basePaletteBank;
    *offset = &actor->base.paletteOffset;
}

void Slime_EmitDeathDebris(struct ChaseActor *actor)
{
    u32 sum;
    /* The actor, then (from the first emission on) the actor's position at 0x5C. */
    void *base = actor;
    struct ContactPosition velocity;
    u16 *paletteOffset;
    u16 *paletteBank;
    BURST(velocity)
    velocity.y = 0x30;
    Slime_DebrisPalette(base, &paletteBank, &paletteOffset);
    sum = *paletteBank + *paletteOffset;
    base = &((struct ChaseActor *)base)->base.body.position;
    SpriteProjectile_Create(base, &velocity, 0xB96C, 0xA929, 6, 0x18, 0x200, 0, sum, 0, 0, 0, 0, 0,
                            0);
    BURST(velocity)
    velocity.y = 0x25;
    {
        u32 sum = *paletteBank + *paletteOffset;
        SpriteProjectile_Create(base, &velocity, 0xB96C, 0xA929, 7, 0x18, 0x200, 0, sum, 0, 0, 0, 0,
                                0, 0);
    }
    BURST(velocity)
    velocity.y = 0x20;
    sum = *paletteBank + *paletteOffset;
    SpriteProjectile_Create(base, &velocity, 0xB96C, 0xA929, 7, 0x18, 0x200, 0, sum, 1, 0, 0, 0, 0,
                            0);
}

static inline u16 Slime_TargetBurstRandom(void)
{
    const u16 *table = gRandomTable;
    u32 index = (gRandomIndex + 1) & 1023;
    gRandomIndex = index;
    index *= 2;
    return *(const u16 *)((u32)table + index);
}

static inline s32 Slime_TargetBurstFixed12(s32 n)
{
    return n >= 0 ? n >> 12 : -((-n) >> 12);
}

static inline void Slime_TargetBurstPolarMotion(struct ContactPosition *v, s32 angle, s32 radius)
{
    v->x = Slime_TargetBurstFixed12(gSineTable[(angle + 64) & 255] * radius);
    v->y = 0;
    v->z = Slime_TargetBurstFixed12(gSineTable[angle & 255] * radius);
}

static inline u16 *Slime_TargetBurstPalette(struct ChaseActor *actor)
{
    return &actor->base.basePaletteBank;
}

static inline u16 *Slime_TargetBurstOffset(struct ChaseActor *actor)
{
    return &actor->base.paletteOffset;
}

static inline u16 *Slime_TargetBurstParameter(struct ChaseActor *actor)
{
    return &actor->base.attacks.knockback[1];
}

static inline u32 *Slime_TargetBurstFlags(struct ChaseActor *actor)
{
    return &actor->base.attacks.attributes[1];
}

// confidence=low: launches three randomized reaction projectiles toward the current target.

void Slime_EmitTargetedReactionBurst(struct ChaseActor *input)
{
    struct ChaseActor *actor = input;
    struct ContactPosition velocity;
    s32 angle;
    u32 variant = Slime_RollGrayHitFlags(actor);
    s16 jitter = Slime_TargetBurstRandom() & 15;
    Chase_Delta(&velocity, &actor->base.body.position, &actor->base.tracking.target->position);
    angle = Math_Atan2(velocity.x, velocity.z);
    Slime_TargetBurstPolarMotion(&velocity, angle + jitter, (Slime_TargetBurstRandom() & 7) + 6);
    velocity.y = 48;
    {
        struct ContactPosition *position;
        u32 sum, attack, response, bits, parameter;
        sum = *(Slime_TargetBurstPalette(actor)) + *(Slime_TargetBurstOffset(actor));
        attack = *(&actor->base.attacks.power[1]);
        response = *(Slime_TargetBurstParameter(actor));
        bits = *(Slime_TargetBurstFlags(actor)) | variant;
        parameter = actor->base.attacks.invincibilityFrames[1];
        position = &actor->base.body.position;
        SpriteProjectile_Create(position, &velocity, 0xB96C, 0xA929, 6, 24, 0, 0, sum, 0, 0, attack,
                                response, bits, parameter);
    }
    jitter = Slime_TargetBurstRandom() & 15;
    Slime_TargetBurstPolarMotion(&velocity, angle + jitter, (Slime_TargetBurstRandom() & 7) + 6);
    velocity.y = 37;
    {
        struct ContactPosition *position;
        u32 sum, attack, response, bits, parameter;
        sum = *(Slime_TargetBurstPalette(actor)) + *(Slime_TargetBurstOffset(actor));
        attack = actor->base.attacks.power[1];
        response = *(Slime_TargetBurstParameter(actor));
        bits = *(Slime_TargetBurstFlags(actor)) | variant;
        parameter = actor->base.attacks.invincibilityFrames[1];
        position = &actor->base.body.position;
        SpriteProjectile_Create(position, &velocity, 0xB96C, 0xA929, 7, 24, 0, 0, sum, 0, 0, attack,
                                response, bits, parameter);
    }
    jitter = Slime_TargetBurstRandom() & 15;
    Slime_TargetBurstPolarMotion(&velocity, angle + jitter, (Slime_TargetBurstRandom() & 7) + 6);
    velocity.y = 32;
    {
        struct ContactPosition *position;
        u32 sum, attack, response, bits, parameter;
        sum = *(Slime_TargetBurstPalette(actor)) + *(Slime_TargetBurstOffset(actor));
        attack = actor->base.attacks.power[1];
        response = *(Slime_TargetBurstParameter(actor));
        bits = *(Slime_TargetBurstFlags(actor)) | variant;
        parameter = actor->base.attacks.invincibilityFrames[1];
        position = &actor->base.body.position;
        SpriteProjectile_Create(position, &velocity, 0xB96C, 0xA929, 6, 24, 0, 0, sum, 1, 0, attack,
                                response, bits, parameter);
    }
}

static inline u32 Slime_RandomSample(void)
{
    const u16 *table = gRandomTable;
    u32 index = (gRandomIndex + 1) & 1023;
    gRandomIndex = index;
    return table[index];
}

static inline s32 Slime_TruncateFixed12(s32 n)
{
    return n >= 0 ? n >> 12 : -((-n) >> 12);
}

static inline void Slime_SetPolarMotion(struct ContactPosition *v, s32 angle, s32 radius)
{
    v->x = Slime_TruncateFixed12(gSineTable[(angle + 64) & 255] * radius);
    v->y = 0;
    v->z = Slime_TruncateFixed12(gSineTable[angle & 255] * radius);
}

static inline u16 *Slime_PaletteBase(struct ChaseActor *actor)
{
    return &actor->base.basePaletteBank;
}

static inline u16 *Slime_PaletteOffset(struct ChaseActor *actor)
{
    return &actor->base.paletteOffset;
}

static inline u16 *Slime_AttackPower(struct ChaseActor *actor)
{
    return &actor->base.attacks.power[1];
}

static inline u16 *Slime_AttackResponse(struct ChaseActor *actor)
{
    return &actor->base.attacks.knockback[1];
}

static inline u32 *Slime_AttackFlags(struct ChaseActor *actor)
{
    return &actor->base.attacks.attributes[1];
}

static inline struct ContactPosition *Slime_Position(struct ChaseActor *actor)
{
    return &actor->base.body.position;
}

/* Emit three reaction projectiles with independent random headings. */

void Slime_EmitScatteredReactionBurst(struct ChaseActor *input)
{
    struct ChaseActor *actor = input;
    struct ContactPosition velocity;
    s32 angle;
    u32 variant = Slime_RollGrayHitFlags(actor);
    s32 jitter = Slime_RandomSample() & 15;
    Chase_Delta(&velocity, &actor->base.body.position, &actor->base.tracking.target->position);
    angle = Slime_RandomSample() & 255;
    Slime_SetPolarMotion(&velocity, angle + jitter, (Slime_RandomSample() & 7) + 12);
    velocity.y = 48;
    {
        u32 sum, attack, response, bits, parameter;
        sum = *(Slime_PaletteBase(actor)) + *(Slime_PaletteOffset(actor));
        attack = *(Slime_AttackPower(actor));
        response = *(Slime_AttackResponse(actor));
        bits = *(Slime_AttackFlags(actor)) | variant;
        parameter = *(&actor->base.attacks.invincibilityFrames[1]);
        SpriteProjectile_Create((Slime_Position(actor)), &velocity, 0xB96C, 0xA929, 6, 24, 0, 0,
                                sum, 0, 0, attack, response, bits, parameter);
    }
    jitter = Slime_RandomSample() & 15;
    angle = Slime_RandomSample() & 255;
    Slime_SetPolarMotion(&velocity, angle + jitter, (Slime_RandomSample() & 7) + 12);
    velocity.y = 37;
    {
        u32 sum, attack, response, bits, parameter;
        sum = *(Slime_PaletteBase(actor)) + *(Slime_PaletteOffset(actor));
        attack = *(Slime_AttackPower(actor));
        response = *(Slime_AttackResponse(actor));
        bits = *(Slime_AttackFlags(actor)) | variant;
        parameter = actor->base.attacks.invincibilityFrames[1];
        SpriteProjectile_Create((Slime_Position(actor)), &velocity, 0xB96C, 0xA929, 7, 24, 0, 0,
                                sum, 0, 0, attack, response, bits, parameter);
    }
    jitter = Slime_RandomSample() & 15;
    angle = Slime_RandomSample() & 255;
    Slime_SetPolarMotion(&velocity, angle + jitter, (Slime_RandomSample() & 7) + 6);
    velocity.y = 32;
    {
        u32 sum, attack, response, bits, parameter;
        sum = *(Slime_PaletteBase(actor)) + *(Slime_PaletteOffset(actor));
        attack = *(Slime_AttackPower(actor));
        response = *(Slime_AttackResponse(actor));
        bits = *(Slime_AttackFlags(actor)) | variant;
        parameter = actor->base.attacks.invincibilityFrames[1];
        SpriteProjectile_Create((Slime_Position(actor)), &velocity, 0xB96C, 0xA929, 6, 24, 0, 0,
                                sum, 1, 0, attack, response, bits, parameter);
    }
}

void Sound_PlaySong(u32);

static inline u8 Slime_TestPendingFlag(u16 mask, const u16 *field)
{
    if (*field & mask)
        return TRUE;
    return FALSE;
}

void Slime_PlayPendingSound(struct ChaseActor *actor)
{
    struct Slime *context = actor->base.context;
    if (Slime_TestPendingFlag(SLIME_FLAG_LANDING_SOUND, &context->flags)) {
        Sound_PlaySong(0x3C2);
        HalfwordFlags_Clear(&context->flags, SLIME_FLAG_LANDING_SOUND);
    }
}

/* A hit that costs all the Slime's health, as if player 1 dealt it, with no attributes: what a
 * pushed puzzle block or a rising floor does to a Slime it cannot move aside. */
void Slime_TakeCrushHit(struct ChaseActor *actor)
{
    s32 health;

    actor->base.reactionDirection = 0;
    actor->base.hitOwners = 1;
    health = actor->base.health;
    actor->base.colliderA.cost = health;
    actor->base.reactionSoundVariant = health;
    actor->base.colliderA.responseParameter = 40;
    actor->base.hitAttributes = 0;
    actor->base.hitReactionFlags = 0;
    actor->base.hitResultFlags = 1;
    SceneActorChase_SetActorFlags(actor, 0x2000);
}

static inline u32 Slime_CollisionDamageFlags(struct ContactCollider *p)
{
    return p->statRewardFlags;
}

static inline u32 Slime_MaskedDamage(struct ChaseActor *actor, u32 flags, u32 mask)
{
    return actor->base.hitReactionFlags & flags & mask;
}

/* onContact, after SceneActorReaction_ResolveDamage. Each hit charges the leap by 80. A hit whose
 * reaction bits miss the low seven of colliderA.statRewardFlags splits the Slime when it is
 * weakened, or 25 times in 256 otherwise. */
u32 Slime_OnHit(struct ChaseActor *actor)
{
    struct Slime *context = actor->base.context;
    u16 *motionFlags;
    u32 damage;
    s32 random;
    if (actor->base.reactionSoundVariant == 0)
        Sound_PlaySong(0x211);
    else
        Sound_PlaySong(0x3bf);
    if (actor->base.paletteOffset == SLIME_COLOR_GRAY)
        Slime_EmitTargetedReactionBurst(actor);
    HalfwordFlags_Clear(&actor->base.motionFlags, 0x20);
    context->launchCharge += 80;
    damage = Slime_MaskedDamage(actor, Slime_CollisionDamageFlags(&actor->base.colliderA), 0x7f);
    motionFlags = &actor->base.motionFlags;
    if (damage == 0 && context->splitScript) {
        if (actor->base.health < context->halfHealth)
            Slime_Split(actor);
        else {
            u32 index = (gRandomIndex + 1) & 1023;
            gRandomIndex = index;
            random = *(const u8 *)(RANDOM_TABLE_ADDR + index * 2);
            if (random <= 24)
                Slime_Split(actor);
        }
    }
    if (actor->base.hitReactionFlags & 0x40000) {
        Slime_ClearReactions(actor, SLIME_REQUESTS_PURSUIT);
        SceneActorChase_SetControl(actor, actor->base.onReaction, SLIME_CONTROL_KNOCKBACK);
        Chase_SetState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
    } else {
        if (SceneActorTurn_Flags(motionFlags, 0x100))
            return 0;
        if (actor->base.health < context->halfHealth ||
            Slime_HasContextFlag(context, SLIME_FLAG_SPLIT)) {
            Slime_ReturnToIdle(actor);
        } else if (*(u32 *)&actor->base.state & 0xffffff) {
            SceneActorChase_SetControl(actor, actor->base.onStanding, SLIME_CONTROL_STAND);
            Chase_SetState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, SLIME_ACTION_STAND);
        }
    }
    return 1;
}

u32 Slime_ConsumeWaitRequest(struct ChaseActor *actor)
{
    if (Slime_TestPendingFlag(SLIME_REQUEST_WAIT, &actor->base.reactionFlags)) {
        Slime_OnInterrupt(actor);
        Slime_ClearReactions(actor, SLIME_REQUEST_WAIT);
    }
    return 1;
}

s32 Slime_CheckRisingGround(struct Slime *slime)
{
    struct RoomActor *actor = &slime->base;

    if ((s32)slime->base.groundHeight - slime->previousGround > 0x1FF) {
        if (TerrainModifiers_FindCellOverride(
                (SceneActorTerrain_GetCellIndex(&slime->base.body.position)), 1)) {
            Slime_TakeCrushHit((struct ChaseActor *)actor);
            actor->groundHeight = slime->previousGround;
        }
    }
    slime->previousGround = actor->groundHeight;
    return 1;
}

void SceneActorControl_DispatchControl(u8 *);

u32 Slime_OnUpdate(struct ChaseActor *actor)
{
    u32 state;
    void **stateCallbacks;
    Slime_ConsumeWaitRequest(actor);
    state = actor->base.state;
    stateCallbacks = actor->base.stateCallbacks;
    Callback_InvokeActor(actor, stateCallbacks[state]);
    SceneActorControl_DispatchControl(actor);
    Slime_CheckRisingGround(actor);
    return 1;
}

void SceneActor_UpdateActiveCallbacks(u8 *);

u32 Slime_Update(struct ChaseActor *actor)
{
    actor->base.tracking.target = &((struct SceneActorChasePlayer *)gPlayers[0])->target;
    SceneActor_UpdateActiveCallbacks((void *)actor);
    return 0;
}

void Sprite_Remove(void *);

void Anim_Remove(void *);

void SceneMessages_UnregisterReceiver(void *);

void Shadow_Destroy(void *);

void TerrainOverlay_QueueRemoveActor(void *);

void SceneBody_Unregister(void *);

void Collider_Remove(void *);

void SceneActorRegistry_UnlinkActor(void *);

u32 Slime_Destroy(struct ChaseActor *actor)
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
    SceneBody_Unregister((u8 *)&actor->base.body);
    Collider_Remove(&actor->base.colliderA);
    SceneActorRegistry_UnlinkActor(actor);
    return 0;
}

void SceneActorRegistry_SetObjectContext(void *, void *, s32, s32);

void SceneActorReaction_OnEnemyDefault(void);

void SceneActorReaction_ResolveDamage(void);

void SceneActorReaction_SinkAndRemove(void);

void SceneActorScript_OnCommand(void *actor, const u16 *command);

void AnimData_SelectPaletteBank(void *, s32);

void SceneActorPlacement_HideActor(void *, s32);

void SceneActorBehavior_InstallCallbackTables(void *);

void SceneActorBehavior_InitializeShadow(void *);

void SceneActorTerrain_ReadScriptParameters(void *);

u8 SceneActorRegistry_LinkActor(void *);

extern SceneActorCommandHandler gMonsterBaseScriptCommands[];

static inline void MonsterInit_InitializeBody(struct ChaseActor *arg0, u32 *fill)
{
    struct SceneActorBody *body = &arg0->base.body;
    struct ContactPosition origin;
    s32 mode, firstLimit, secondLimit;
    s32 scriptVariant;
    arg0->base.behaviorFlags = 0;
    arg0->base.statusFlags = 0;
    arg0->base.enabled = 0;
    arg0->base.bounceTenths = 8;
    arg0->base.placementFlags = MonsterInit_ReadKeywordHalfword(0x4D, 0);
    MonsterInit_ClearPosition(fill, &origin);
    mode = Script_GetKeywordValue(0x4E, 0);

    MonsterInit_ReadTargeting(&MonsterInit_ReadAttacks(arg0)->base.tracking);

    if (Script_SeekToKeyword(0x6C)) {
        firstLimit = MonsterInit_ReadWord(0x12C);
        secondLimit = MonsterInit_ReadWord(0x12C);
    } else {
        firstLimit = 0;
        secondLimit = 0;
    }

    if (Script_GetKeywordValue(0x62, 0))
        MonsterInit_SetStatusFlags(arg0, 0x200);
    arg0->base.findScript = MonsterInit_ReadKeywordHalfword(0x46, 0);
    arg0->base.scriptId = MonsterInit_ReadKeywordHalfword(0x52, 0);

    if (Script_SeekToKeyword(0x41)) {
        MonsterInit_SetInitialHealth(arg0, MonsterInit_ReadHalfword(0));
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
    arg0->base.hudKind = MonsterInit_ReadKeywordHalfword(0x4B, 2);
    scriptVariant = (s16)MonsterInit_ReadKeywordHalfword(0x56, -1);
    if ((s16)scriptVariant < 0)
        scriptVariant = 0xFFFF;
    arg0->base.hudLabel = scriptVariant;
    if (Script_GetKeywordValue(0x48, 0))
        MonsterInit_SetStatusFlags(arg0, 0x800);

    SceneBody_Init(body, mode, &origin, 0, 4, arg0);
    SceneBody_SetSprite(body, MonsterInit_GetDrawableKind(arg0) ? 0 : arg0->base.drawable);
    SceneBody_SetMovementProbe(body, ((struct Slime *)arg0)->base.movementProbe, 0x40, 0x40);
}

static inline void Slime_ReadPalette(struct ChaseActor *actor, u16 base, u16 alternate)
{
    s32 r1v;
    actor->base.paletteOffset = MonsterInit_ReadKeywordHalfword(0x43, 0);
    actor->base.basePaletteBank = base;
    actor->base.paletteAlternateBank = alternate;
    MonsterInit_SetAlternatePaletteOffset(actor, MonsterInit_GetPaletteOffset(actor) + 0xCC);
    r1v = MonsterInit_GetPaletteBase(actor) + MonsterInit_GetPaletteOffset(actor);
    if (MonsterInit_GetDrawableKind(actor) == 0)
        AnimData_SelectPaletteBank(
            &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->graphics, r1v);
    else
        ((struct SceneActorRegistryTileDrawable *)actor->base.drawable)->palette =
            gPaletteBankData + (r1v << 5);
    if (MonsterInit_GetDrawableKind(actor) == 1)
        MonsterInit_SetWidgetPalette(
            &((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile,
            SceneActorRegistry_GetTotalLinks() - 0x5FFF);
}

static inline void MonsterInit_InstallPrimary(struct ChaseActor *actor, void *onUpdate,
                                              void *moveQuery, void *onEntry,
                                              void *onAlternateEntry, void *onStanding,
                                              void *hidden, void *onReaction, void *onDefeat,
                                              void *defaultReaction, void *targetQuery,
                                              void *damage, void *contact)
{
    MonsterInit_SetBehaviorFlags(actor, 0x2000);
    actor->base.onUpdate = onUpdate;
    MonsterInit_WriteCallback(&actor->base.animationQuery.opaque, moveQuery);
    actor->base.onEntry = onEntry;
    actor->base.onAlternateEntry = onAlternateEntry;
    actor->base.onStanding = onStanding;
    actor->base.onReaction = onReaction;
    actor->base.onDefeat = onDefeat;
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

static inline void Slime_InstallCompletionCallbacks(struct ChaseActor *actor)
{
    actor->base.onMessage = SceneActorScript_OnCommand;
    actor->base.update = (SceneActorResultCallback)Slime_Update;
    actor->base.destroy = (SceneActorResultCallback)Slime_Destroy;
}

static inline void Slime_InstallRoutes(struct ChaseActor *actor)
{
    actor->base.routeReset = Slime_ResetIdlePlayback;
    actor->base.reactionGate = Slime_FollowPlayer;
    MonsterInit_WriteCallback(&actor->base.contactQuery.opaque, Slime_CheckTargetInReach);
    actor->base.onLanding = Slime_PlayPendingSound;
}

static inline u8 Slime_TestFlags(struct Slime *slime, u32 mask)
{
    if (slime->flags & mask)
        return 1;
    return 0;
}

static inline void Slime_SetFlags(struct Slime *slime, u16 mask)
{
    slime->flags |= mask;
}

static inline s32 MonsterInit_UpdateTerrainCell(struct ChaseActor *actor)
{
    struct ContactPosition *position = &actor->base.body.position;
    actor->base.terrainCell = MonsterInit_CellId(position);
    return MonsterInit_TerrainHeight(MonsterInit_GetTerrainCell(actor), position);
}

s32 Slime_Init(void *object)
{
    struct Slime *slime = object;
    struct ChaseActor *actor = object;
    u32 zero; // concession-ok(const-local): CpuSet reads this source word when filling the initial positions.
    struct ContactPosition origin;
    u32 flag;
    s32 splitPiece;
    s32 health;
    slime->flags = 0;
    SceneActorRegistry_SetObjectContext(actor, actor, 0, 0);
    MonsterInit_SetCategory(actor, MONSTER_CATEGORY_SLIME);
    Slime_InitProfile(actor);
    if (MonsterInit_GetDrawableKind(actor) == 0) {
        u8 *drawable;
        actor->base.drawable = Heap_Alloc(0x5C);
        Memory_Clear(actor->base.drawable, 0x5C);
        drawable = MonsterInit_Drawable(actor);
        MonsterInit_InitializeSprite(drawable, 0xB96C, 0xA929);
        if (MonsterInit_GetCategory(actor) == 0x11 || MonsterInit_GetCategory(actor) == 0x17)
            drawable[7] = 1;
        actor->base.body.direction = 0;
    } else {
        u8 *drawable;
        void *resource;
        actor->base.drawable = Heap_Alloc(0x80);
        Memory_Clear(actor->base.drawable, 0x80);
        drawable = actor->base.drawable;
        MonsterInit_ClearPosition(&zero, &origin);
        resource = ScriptProc_Start(0xCB05, 0xB96C);
        *(struct DisplayResourceHeader *)drawable = *(struct DisplayResourceHeader *)resource;
        ResourceHeader_Relocate(drawable, resource);
        AnimSprite_InitLinked((void *)&((struct SceneActorAnimationTileDrawable *)drawable)->tile,
                              drawable, 0, 0, 2, 2, 0x3C, &origin);
        actor->base.animationIndex = 0xFF;
    }
    MonsterInit_InitializeBody(actor, &zero);
    slime->halfHealth = MonsterInit_GetHealth(actor) >> 1;
    if (Script_SeekToKeyword('p')) {
        s32 ground;
        actor->base.body.position.x = MonsterInit_ReadHalfword(0);
        actor->base.body.position.y = MonsterInit_ReadHalfword(0);
        actor->base.body.position.z = MonsterInit_ReadHalfword(0);
        ground = MonsterInit_UpdateTerrainCell(actor);
        actor->base.groundHeight = ground;
        slime->previousGround = ground;
        if (MonsterInit_GetDrawableKind(actor) == 0)
            ((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sprite.position =
                actor->base.body.position;
        else
            ((struct SceneActorRegistryTileDrawable *)actor->base.drawable)->position =
                actor->base.body.position;
    }
    splitPiece = Script_SeekToKeyword('j');
    if (splitPiece) {
        actor->base.secondaryMotion.x = MonsterInit_ReadHalfword(0);
        actor->base.secondaryMotion.y = MonsterInit_ReadHalfword(0);
        actor->base.secondaryMotion.z = MonsterInit_ReadHalfword(0);
        Slime_SetFlags(slime, SLIME_FLAG_SPLIT | SLIME_FLAG_LANDING_SOUND);
        health = Script_GetKeywordValue('m', 0);
        if (health)
            actor->base.defaultHealth = health;
        actor->base.bounceTenths = 1;
    } else {
        actor->base.bounceTenths = splitPiece;
    }
    actor->base.colliderA.responseValue = MonsterInit_ReadKeywordHalfword('n', 0);
    slime->launchThreshold = SLIME_LAUNCH_THRESHOLD;
    actor->base.heightOffset = Script_GetKeywordValue('f', 0);
    if (actor->base.heightOffset)
        Slime_SetFlags(slime, SLIME_FLAG_LANDING_SOUND);
    Slime_ReadSplitScript(actor);
    Slime_ReadPalette(actor, 0xCC, 0x192);
    Slime_InitColliders(actor);
    MonsterInit_InstallPrimary(actor, Slime_OnUpdate, Slime_GetAnimationMovePulse, 0,
                               Slime_ResetAnimation, Slime_Jiggle, 0, Slime_UpdateKnockback,
                               Slime_RunDefeatScript, SceneActorReaction_OnEnemyDefault, 0,
                               SceneActorReaction_ResolveDamage, Slime_OnHit);
    Slime_InstallRoutes(actor);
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
        MonsterInit_SetState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, SLIME_ACTION_STAND);
        SceneActorChase_SetControl(actor, MonsterInit_GetStandingControl(actor),
                                   SLIME_CONTROL_STAND);
    }
    MonsterInit_InitializeRegion(actor);
    if (MonsterInit_TestMotionFlags(actor, 0x40))
        MonsterInit_MaskColliderFlags(&actor->base.colliderA, ~0x100);
    if (Script_GetKeywordValue('S', 0) || !MonsterInit_IsInCurrentRegion(actor))
        SceneActorPlacement_HideActor(actor, 0);
    SceneActorAnimation_SelectDirectionalEntry(actor, 0);
    if (MonsterInit_GetDrawableKind(actor) == 0)
        DisplaySequence_Step(actor->base.drawable);
    else
        Anim_Step(&((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile,
                  actor->base.drawable);
    MonsterInit_ClearReceiver(actor);
    if (Slime_TestFlags(slime, SLIME_FLAG_SPLIT)) {
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, SLIME_CONTROL_IDLE);
        MonsterInit_SetState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, SLIME_ACTION_WANDER);
        MonsterInit_SetStatusFlags(actor, 0x800);
    }
    SceneActorBehavior_InstallCallbackTables(actor);
    Slime_InstallActionHandlers(actor);
    Slime_InstallAlertHandlers(actor);
    MonsterInit_SaveControl(MonsterInit_SavedControlOf(actor), actor);
    Slime_InstallCompletionCallbacks(actor);
    if (!SceneActorRegistry_LinkActor(actor))
        return -1;
    return 0;
}

void Slime_Create(void)
{
    void *slime = Heap_Alloc(sizeof(struct Slime));
    if (slime != 0) {
        Memory_Clear(slime, sizeof(struct Slime));
        if (Slime_Init(slime) < 0) {
            Slime_Destroy(slime);
            Heap_Free(slime);
        }
    }
}
