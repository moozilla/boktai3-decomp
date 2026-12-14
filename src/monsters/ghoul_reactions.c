#include "monsters/ghoul_states.h"
#include "engine/word_flags.h"
#include "scene/actor/scene_actor_drawable_flags.h"
#include "global.h"
#include "player/player.h"
#include "scene/actor/scene_actor_reaction.h"
#include "scene/motion/scene_actor_chase_reaction.h"
#include "scene/collision/scene_actor_delayed_response.h"
#include "engine/video/display_sequence.h"
#include "scene/motion/scene_actor_displacement.h"
#include "scene/motion/scene_actor_stagger.h"
#include "effects/particles/spark_particle.h"
#include "scene/motion/scene_actor_chase.h"
#include "scene/actor/scene_actor_behavior.h"
#include "script/script_utility.h"
#include "engine/engine.h"
#include "scene/actor/scene_actor_part_burst.h"
#include "monsters/ghoul_disc.h"
#include "ui/books/bestiary.h"
#include "scene/actor/scene_actor_init_actor.h"

void ActorShadow_Enable(void *);

void Ghoul_ResetRouteState(struct ChaseActor *);

void Sound_PlaySong(u32);

void SceneActorPalette_ClearCompletedTransitions(void);

static inline u8 Ghoul_IsRevivalReady(struct ChaseActor *actor)
{
    return actor->base.restart;
}

void Ghoul_Revive(struct ChaseActor *actor)
{
    s32 health;
    struct DisplaySequenceState *a;
    if (SceneActorReaction_TakePrepared(actor)) {
        ActorShadow_Enable(actor->base.shadow);
        ActorStatus_SetBodyBit(actor, 0);
        SceneActorReaction_BeginRevival(&actor->base, 1);
    }
    a = &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence;
    if (a->index == 3 && a->elapsed == 4)
        Sound_PlaySong(0xEE);
    if (!Ghoul_IsRevivalReady(actor))
        return;
    Ghoul_ResetRouteState(actor);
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
    health = actor->base.defaultHealth;
    if (health <= 0)
        health = 0;
    actor->base.health = health;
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

static inline void Ghoul_RewindAnimation(struct DisplaySequenceState *sequence)
{
    sequence->elapsed = 0;
}

void Ghoul_OnGroupAnimate(struct ChaseActor *actor)
{
    struct DisplaySequenceState *sequence;

    if (SceneActorReaction_TakePrepared(actor))
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, GHOUL_ANIMATION_THROW);
    sequence = &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence;
    if (sequence->index == 7 && sequence->elapsed == (sequence->duration != 0) &&
        sequence->duration != 1) {
        sequence->index = 2;
        Ghoul_RewindAnimation(
            &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence);
    }
}

/* Bat variant of SceneActorReaction_ResumeSavedTarget (tentative): after 60 frames it
 * resumes either the saved route target (kind 1) or, when flag 0x80 is set, group +0x48
 * (kind 0x1A); before that it rewinds a mode-2 animation. */

void SceneActor_FacePositionXZ(void *, s32, s32);

void Ghoul_ReturnToRoute(struct ChaseActor *actor, s32 frame)
{
    struct SceneActorChaseGroup *group = &actor->group;
    if (SceneActorReaction_TakePrepared(actor)) {
        SceneActorAnimation_SelectDirectionalEntry((void *)actor, GHOUL_ANIMATION_LOOK_AROUND);
        actor->base.restart = 0;
    }
    if (frame > 60) {
        if (!actor->base.restart)
            return;
        actor->base.stepDone = 1;
        if (SceneActorChase_QueryMotionFlags(actor, 0x80)) {
            void *target;
            SceneActor_FacePositionXZ(&actor->base.body,
                                     ((struct ChaseRouteProbe *)group->route)->destination.x,
                                     ((struct ChaseRouteProbe *)group->route)->destination.z);
            SceneActorAnimation_SelectDirectionalEntry(&actor->base, GHOUL_ANIMATION_STAND);
            SceneActorChase_SetControl(actor, group->common.gate.control, 0x1A);
            SceneActorChase_SetState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, GHOUL_ACTION_CONTACT_ROUTE);
            SceneActorChase_SetFlagComponent(
                (struct SceneActorChaseFlags16 *)&group->common.gate.flags, 4);
        } else {
            void *target;
            SceneActor_FacePositionXZ(&actor->base.body,
                                     ((struct ChaseRouteProbe *)group->route)->destination.x,
                                     ((struct ChaseRouteProbe *)group->route)->destination.z);
            SceneActorAnimation_SelectDirectionalEntry(&actor->base, GHOUL_ANIMATION_STAND);
            SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, GHOUL_CONTROL_WALK);
            SceneActorChase_SetState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, GHOUL_ACTION_ROUTE_COMPLETION);
            SceneActorChase_SetActorFlags(actor, 16);
        }
    } else {
        struct DisplaySequenceState *anim =
            &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence;
        if (anim->index == 2) {
            if (anim->elapsed == (anim->duration != 0) && anim->duration != 1)
                anim->elapsed = 0;
        }
    }
}

static inline void Ghoul_BeginDelayedRecovery(struct ChaseActor *actor)
{
    SceneActorAnimation_SelectDirectionalEntry(&actor->base, GHOUL_ANIMATION_STAND);
    SceneActorChase_SetTypedState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 1, 0);
    /* typed form only for the match: see scene_actor_control_begin.h */
    SceneActorChase_SetTypedControl(actor, SceneActorReaction_RestoreAfterDelay, 14);
}

static inline u16 *Ghoul_PrepareLanding(struct ChaseActor *actor, s32 frame)
{
    struct DisplaySequenceState *animation;
    u16 *reactionFlags;
    if (SceneActorReaction_TakePrepared(actor))
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, GHOUL_ANIMATION_HIT);
    SceneActorChase_OrReactionFlags(actor, 0x10);
    reactionFlags = &actor->base.reactionFlags;
    if (frame <= 17) {
        animation = &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence;
        if (animation->index == 0 && animation->elapsed == (animation->duration != 0) &&
            animation->duration != 1)
            animation->elapsed = 0;
    }
    return reactionFlags;
}

/* Resume the suspended landing reaction, then queue pursuit or the home route. */

void Ghoul_RecoverFromLanding(struct ChaseActor *actor, s32 frame)
{
    struct SceneActorChaseGroup *group = &actor->group;
    u16 *reactionFlags = Ghoul_PrepareLanding(actor, frame);
    if (!actor->base.restart)
        return;
    actor->base.stepDone = 1;
    if (SceneActorChase_QueryMotionFlagComponent(actor, 2)) {
        SceneActorChase_SetTypedState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
        /* typed form only for the match: see scene_actor_control_begin.h */
        SceneActorChase_SetTypedControl(actor, group->contactControl, 7);
        HalfwordFlags_Clear(reactionFlags, 0x983);
        return;
    }
    if (SceneActorChase_QueryMotionFlagComponent(actor, 0x80)) {
        Ghoul_BeginDelayedRecovery(actor);
        SceneActorDelay_Prepare(&group->response, group->common.gate.control, 12, 30);
        SceneActorChase_Arrive(actor);
        return;
    }
    Ghoul_BeginDelayedRecovery(actor);
    SceneActorDelay_Prepare(&group->response, actor->base.onAlternateEntry, 7, 60);
    actor->base.animationDurationScale = 64;
    SceneActorChase_SetActorFlags(actor, 0x10);
    SceneActorChase_ClearMotionFlagComponent(actor, 0x20);
    SceneActorChase_SnapToRoute(group->destination, &group->homeRoute);
    if (!SceneActorChase_TryRoute(actor, group->route, &actor->base.body.position,
                                  group->destination)) {
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0);
        SceneActorChase_SetTypedState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
        return;
    }
    group->destination->pad = 1;
}

/* Ease recoil displacement, then select route or pursuit recovery. */

void Ghoul_RecoverFromHit(struct ChaseActor *actor, s32 frame)
{
    struct DisplaySequenceState *animation =
        &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence;
    struct SceneActorChaseGroup *group = &actor->group;
    if (SceneActorReaction_TakePrepared(actor))
        SceneActorStagger_BeginRecoil(actor, 0xD4, 0x12A);
    SceneActorStagger_EnableMovementEffects(actor);
    if (frame <= 17 && animation->index == 0 && animation->elapsed == (animation->duration != 0) &&
        animation->duration != 1)
        animation->elapsed = 0;
    SceneActorStagger_UpdateSparks(actor, frame);
    if (!SceneActorDisplacement_Step(&actor->base) || !actor->base.restart)
        return;
    actor->base.stepDone = 1;
    ActorStatus_ClearMotionFlags(actor, 0x120);
    SceneActorChase_ClearActorFlags(actor, 0x80);
    if (actor->base.hitReactionFlags & 0x80000) {
        SceneActorChase_SetReactionFlags(actor, 2);
        return;
    }
    if (SceneActorChase_QueryMotionFlags(actor, 8)) {
        SceneActorChase_SetState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
        SceneActorChase_SetControl(actor, Ghoul_RecoverFromLanding, GHOUL_CONTROL_LANDING);
        ActorStatus_ClearMotionFlags(actor, 8);
        actor->base.animationDurationScale = 64;
        return;
    }
    if (SceneActorChase_QueryMotionFlags(actor, 0x80)) {
        SceneActorChase_SetActorFlags(actor, 0x80);
        SceneActorChase_GroupSetFlags(group, 4);
        SceneActorChase_TrackPlayer(actor);
        if (!SceneActorChase_Arrive(actor) &&
            !SceneActorChase_TryRoute(actor, group->route, &actor->base.body.position,
                                      &actor->base.tracking.target->position)) {
            Callback_InvokeActor(actor, group->fallback);
            return;
        }
        SceneActorChase_SetControl(actor, group->common.gate.control, 0x1A);
        SceneActorChase_SetBehavior(actor, GHOUL_ACTION_CONTACT_ROUTE);
        return;
    }
    SceneActorChase_TrackPlayer(actor);
    SceneActorChase_SetActorFlags(actor, 0x10);
    group->destination->pad = 0;
    if (!SceneActorChase_Arrive(actor) &&
        !SceneActorChase_TryRoute(actor, group->route, &actor->base.body.position,
                                  &actor->base.tracking.target->position)) {
        Callback_InvokeActor(actor, group->fallback);
        return;
    }
    SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, GHOUL_CONTROL_WALK);
    SceneActorChase_SetBehavior(actor, GHOUL_ACTION_ROUTE_COMPLETION);
    actor->base.animationDurationScale = 32;
}

// confidence=low: reacts to the context probe flag and enters behavior 15 after clearing it.

void Ghoul_StartRetreat(struct ChaseActor *actor)
{
    struct Ghoul *ghoul = actor->base.context;
    if (SceneActorReaction_TakePrepared(actor))
        return;
    if (Ghoul_TestDiscFlags(ghoul, GHOUL_DISC_RETREAT_READY)) {
        if (actor->base.tracking.distance > 0xFFFF)
            SceneActorAnimation_SelectDirectionalEntry(actor, GHOUL_ANIMATION_STAND);
        Ghoul_SelectRetreatRoutePoint(actor);
        Ghoul_ClearDiscFlags(ghoul, GHOUL_DISC_RETREAT_READY);
        Chase_SetBehavior(actor, GHOUL_ACTION_RETREAT);
    } else
        SceneActorAnimation_SelectDirectionalEntry(actor, GHOUL_ANIMATION_WALK);
}

/* Bat defeat state (tentative; compare SceneActorReaction_BeginHiddenDefeat): on entry it
 * releases attachments, shows the drawable and clears the route; every 12 frames it emits
 * sparks while flag 8 is set, then a six-spark burst, the defeat script, the event flag and
 * the switch to SceneActorControl_OnIdle. */

void SceneActorAttachment_ReplaceResponseSlot(void *, u32, u32, u32);

void SceneActorEffects_AdvanceSteps(void *, u32);

void SceneActorBehavior_CallDropScript(void *);

void SceneActorPlacement_PlayCategoryEventSound(void *);

static inline u32 Flag(struct ChaseActor *actor, u32 maskInput, u32 off)
{
    u32 mask = maskInput;
    return off == 0x2D4 ? actor->base.motionFlags & mask : actor->base.behaviorFlags & mask;
}

static inline u32 Random4(void)
{
    u32 index = (gRandomIndex + 1) & 1023;
    u32 v;
    gRandomIndex = index;
    index *= 2;
    v = *(const u16 *)((u32)gRandomTable + index);
    v &= 3;
    return v + 1;
}

static inline u16 Ghoul_ReadDefeatMotionFlags(struct ChaseActor *actor, u16 mask, u16 **field)
{
    u16 *flags = &actor->base.motionFlags;
    u16 value = *flags & mask;
    *field = flags;
    return value;
}

void Ghoul_UpdateDefeat(struct ChaseActor *actor, s32 frame)
{
    s32 values[8];
    struct ContactPackedVector rangeA;
    struct ContactPosition rangeB;
    struct ScriptUtilityArguments arguments;
    struct SceneActorAnimationSequenceDrawable *drawable = actor->base.drawable;
    struct DisplaySequenceState *animation = &drawable->sequence;
    u16 script;
    if (SceneActorReaction_TakePrepared(actor)) {
        SceneActorAnimation_SelectDirectionalEntry((void *)actor, GHOUL_ANIMATION_DEFEAT);
        actor->base.restart = 0;
        SceneActorAttachment_ReplaceResponseSlot(actor, 0, 127, 0);
        SceneActorAttachment_ReplaceResponseSlot(actor, 1, 127, 0);
        SceneActorAttachment_ReplaceResponseSlot(actor, 3, 127, 0);
        SceneActorEffects_AdvanceSteps(actor, 4);
        drawable->sprite.flags |= 2;
        SceneActorPlacement_PlayCategoryEventSound(actor);
        if (Flag(actor, 8, 0x2D4))
            Sound_PlaySong(0x12A);
        {
            struct SceneActorRegistryControl *control = &actor->group.common.control;
            SceneActorChase_ClearWordFlags(&actor->base.behaviorFlags, 0x141C0);
            control->targetId = 0;
            control->field14 = 0;
            control->timer = 0;
        }
        {
            (&actor->base.colliderA)->flags |= 4;
        }
    }
    SceneActorTerrain_ClearCollisionTimers((void *)actor);
    if (Mod(frame, 12) == 0 && Flag(actor, 8, 0x2D4)) {
        rangeA.x = 60;
        rangeA.y = 60;
        rangeA.z = 40;
        SparkParticle_Spawn(&actor->base.body.position, Random4(), &rangeA,
                            actor->base.body.direction + 128, 10, 8, 2, 2);
    }
    if (frame <= 0x22)
        animation->elapsed = 0;
    if (animation->index <= 2) {
        drawable->sprite.palette = 0x46;
        drawable->sprite.paletteVariant = 0x46;
    } else {
        drawable->sprite.palette = 0x40;
        drawable->sprite.paletteVariant = 0x40;
    }
    if (!actor->base.restart)
        return;
    actor->base.stepDone = 1;
    if (!Flag(actor, 0x400, 0x2CC)) {
        u8 category;
        const u16 *table;
        SceneActorBehavior_CallDropScript(actor);
        rangeB.x = 80;
        rangeB.y = 60;
        rangeB.z = 60;
        table = gRandomTable;
        SCENE_ACTOR_SPAWN_DEFEAT_SPARK_RING(actor, &rangeB, table, 32);
        SCENE_ACTOR_SPAWN_DEFEAT_SPARK_RING(actor, &rangeB, table, 64);
        SCENE_ACTOR_SPAWN_DEFEAT_SPARK_RING(actor, &rangeB, table, 94);
        SCENE_ACTOR_SPAWN_DEFEAT_SPARK_RING(actor, &rangeB, table, 128);
        SCENE_ACTOR_SPAWN_DEFEAT_SPARK_RING(actor, &rangeB, table, 196);
        SCENE_ACTOR_SPAWN_DEFEAT_SPARK_RING(actor, &rangeB, table, 240);
        category = actor->base.category;
        if (category == 4 || category == 1 || category == 5 || category == 7 || category == 6 ||
            category == 0x18 || category == 0x19)
            Sound_PlaySong(0xE5);
    }
    script = (u16)actor->base.defeatScript;
    if (script) {
        values[0] = actor->base.body.position.x;
        values[1] = actor->base.body.position.y;
        values[2] = actor->base.body.position.z;
        values[3] = actor->base.scriptArguments[0];
        values[4] = actor->base.scriptArguments[1];
        values[5] = actor->base.scriptArguments[2];
        values[6] = (s32)actor->base.hitOwners;
        values[7] = actor->base.body.id;
        arguments.count = 8;
        arguments.values = values;
        Script_Call(script, &arguments);
    }
    {
        u16 *flags;
        if (!Ghoul_ReadDefeatMotionFlags(actor, 0x4000, &flags) &&
            (u32)(actor->base.category - 11) > 2)
            Bestiary_UnlockEntry(
                Bestiary_GetEntryForActor(actor->base.category, actor->base.paletteOffset));
        actor->base.attachmentTimer = 0;
        drawable->sprite.palette = 0x40;
        drawable->sprite.paletteVariant = 0x40;
        drawable->sprite.flags = (drawable->sprite.flags & ~2) | 1;
        if (!SceneActorChase_FlagComponentBits((struct SceneActorChaseFlags16 *)flags, 0x4000)) {
            SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
            SceneActorChase_SetState(actor, SCENE_ACTOR_STATE_WITHDRAWN, 0, SCENE_ACTOR_WITHDRAWN_HIDE_OFFSCREEN);
        }
    }
    ActorShadow_Disable(actor->base.shadow);
}
