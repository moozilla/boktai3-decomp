#include "effects/particles/spark_particle_spawn.h"
#include "scene/collision/scene_actor_restoration.h"
#include "scene/motion/scene_actor_availability.h"
#include "scene/motion/scene_actor_chase.h"
#include "effects/particles/scene_particle_burst_api.h"
#include "global.h"
#include "scene/actor/scene_actor_drawable_flags.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "player/player.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "engine/math/rotation_phase.h"
#include "scene/actor/scene_actor_reset.h"
#include "monsters/axe/axe.h"
#include "engine/math/math_shift.h"
#include "engine/word_flags.h"
#include "npc/manager/scene_actor_animation.h"
#include "scene/actor/scene_actor_state.h"
#include "scene/actor/scene_actor_behavior.h"
#include "scene/actor/scene_actor_reaction.h"
#include "script/script_utility.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"
#include "scene/collision/scene_actor_collision.h"
#include "scene/collision/contact_actor.h"
#include "scene/motion/scene_actor_terrain.h"
#include "engine/engine.h"
#include "engine/video/display_track.h"
#include "engine/video/render.h"
#include "scene/actor/scene_actor_palette.h"
#include "scene/actor/scene_actor_placement.h"
#include "scene/actor/scene_actor_registry.h"
#include "player/cutscene/player_cue_sequence.h"
#include "engine/video/display_animation.h"
#include "scene/collision/contact_swarm.h"
#include "engine/video/display_sprite_playback.h"
#include "engine/video/display_sequence_inline.h"
#include "monsters/scene_route_sample.h"
#include "monsters/scene_actor_init_group.h"
#include "monsters/scene_actor_init_primitives.h"
#include "monsters/scene_actor_init_graphics.h"
#include "monsters/scene_actor_init_body.h"
#include "scene/motion/scene_actor_turn.h"
#include "engine/math/movement_curve.h"
#include "scene/motion/scene_actor_displacement.h"
#include "scene/motion/scene_actor_stagger.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/motion/scene_actor_route.h"
#include "bosses/vanargand/vanargand_parts.h"

void Axe_EmitMotionTrail(struct ChaseActor *actor);

void Axe_UpdateReturningTrail(struct ChaseActor *p, s32 frame);

void Axe_UpdateTrailFadeIn(struct ChaseActor *actor, s32 frame)
{
    struct RotatingDrawable *sprite;
    if (SceneActorReaction_TakePrepared(actor)) {
        struct RotatingDrawable *enteredSprite = actor->base.drawable;
        enteredSprite->flags |= 2;
    }
    Axe_EmitMotionTrail(actor);
    sprite = actor->base.drawable;
    if (sprite->angle <= 0x13)
        sprite->angle++;
    if (frame > 0x3C) {
        struct RotatingDrawable *endingSprite = actor->base.drawable;
        endingSprite->angle = 0x14;
        SceneActorChase_SetControl(actor, Axe_UpdateReturningTrail, 0x28);
    }
}

// confidence=low: axe attack behavior inferred from orbit and trail state updates.

// confidence=low: sends the axe trail toward the player, then returns it to the actor.

extern s16 gSineTable[];

void Axe_UpdateTrailColliders(struct ChaseActor *actor);

void Axe_EmitTrailSprite(struct ChaseActor *actor, const struct ContactPosition *position,
                                u32 angle);

void Sound_PlaySong(u32);

s32 Math_Atan2(s32, s32);

void Axe_SettleRotation(struct RoomActor *actor, s32 elapsed);

static inline s32 Scale(s32 value)
{
    if (value >= 0)
        return value >> 12;
    return -(-value >> 12);
}

static inline void Velocity(struct ContactPosition *out, u8 angle, s32 speed)
{
    out->x = Scale(speed * gSineTable[(angle + 64) & 255]);
    out->y = 0;
    out->z = Scale(speed * gSineTable[angle]);
}

static inline void Advance(struct ContactPosition *a, struct ContactPosition *b)
{
    a->x = b->x + a->x;
    a->y = b->y + a->y;
    a->z = b->z + a->z;
}

static inline s32 AngleDifference(s32 a, s32 b)
{
    s32 delta = a - b;
    if (delta > 128)
        delta -= 256;
    else if (delta < -128)
        delta += 256;
    return delta;
}

static inline s32 LengthSquared(struct ContactPosition *v)
{
    return v->x * v->x + v->z * v->z;
}

static inline s32 Absolute(s32 value)
{
    if (value < 0)
        value = -value;
    return value;
}

void Axe_UpdateReturningTrail(struct ChaseActor *actor, s32 frame)
{
    struct Axe *trail = actor->base.context;
    u32 previous;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        ((struct RotatingDrawable *)actor->base.drawable)->flags |= 2;
        Velocity(&trail->trailVelocity, actor->base.tracking.heading, 12);
        trail->trailHeading = actor->base.tracking.heading;
        trail->trailPosition = actor->base.body.position;
        trail->trailAngle = ((struct RotatingDrawable *)actor->base.drawable)->angle;
        trail->trailSpinRate = 1;
    }
    previous = ((struct RotatingDrawable *)actor->base.drawable)->angle;
    ((struct RotatingDrawable *)actor->base.drawable)->angle = previous - trail->trailSpinRate;
    if ((frame & 1) && trail->trailSpinRate <= 11)
        trail->trailSpinRate++;
    Axe_UpdateTrailColliders(actor);
    if ((s32)previous < ((struct RotatingDrawable *)actor->base.drawable)->angle)
        Sound_PlaySong(0x169);
    if (frame <= 119) {
        struct ContactPosition delta;
        Axe_EmitTrailSprite(actor, &trail->trailPosition, trail->trailAngle);
        Advance(&trail->trailPosition, &trail->trailVelocity);
        trail->trailAngle -= trail->trailAngleDecay;
        Vanargand_Difference(&delta, (void *)&gPlayers[0]->body.position, &trail->trailPosition);
        if (Absolute(AngleDifference(Math_Atan2(delta.x, delta.z), trail->trailHeading)) > 32)
            trail->trailHeading += 4;
        Velocity(&trail->trailVelocity, trail->trailHeading, trail->returningTrailSpeed);
    } else {
        struct ContactPosition delta;
        Axe_EmitTrailSprite(actor, &trail->trailPosition, trail->trailAngle);
        Advance(&trail->trailPosition, &trail->trailVelocity);
        trail->trailAngle -= 6;
        Vanargand_Difference(&delta, &actor->base.body.position, &trail->trailPosition);
        if (Absolute(AngleDifference(Math_Atan2(delta.x, delta.z), trail->trailHeading)) > 12)
            trail->trailHeading += 6;
        Velocity(&trail->trailVelocity, trail->trailHeading, 8);
        if (LengthSquared(&delta) <= 1023 || frame > 600) {
            trail->trailPosition = actor->base.body.position;
            SceneActorChase_SetControl(actor, Axe_SettleRotation, 0x29);
        }
    }
}

void Axe_SettleRotation(struct RoomActor *actor, s32 elapsed)
{
    struct Axe *axe = actor->context;
    struct RotatingDrawable *drawable = actor->drawable;
    s32 angle;
    u32 previous;
    const struct RotatingDrawable *current;
    if (SceneActorControl_TakeFlag(&actor->controlEntered)) {
        drawable->flags |= 2;
        axe->trailSpinRate = 12;
        axe->easeFrames = 30;
    }
    angle = NormalizeAngle(drawable->angle);
    Axe_EmitMotionTrail(actor);
    previous = drawable->angle;
    drawable->angle = previous - axe->trailSpinRate;
    current = actor->drawable;
    if ((s32)previous < current->angle)
        Sound_PlaySong(0x169);
    if (elapsed > 29) {
        s32 magnitude = angle < 0 ? -angle : angle;
        if (magnitude <= 12) {
            drawable->angle = 0;
            actor->stepDone = 1;
        }
    }
}

void Axe_UpdateFadeOut(struct ChaseActor *actor, s32 frame)
{
    u8 entered = SceneActorReaction_TakePrepared(actor);
    struct RotatingDrawable *sprite = actor->base.drawable;
    s32 previous;
    const struct RotatingDrawable *updated;
    if (entered)
        sprite->flags |= 2;
    previous = sprite->angle;
    sprite->angle = previous - 6;
    updated = actor->base.drawable;
    if (previous < updated->angle)
        Sound_PlaySong(0x169);
    if (frame > 0x2B) {
        struct RotatingDrawable *ending = actor->base.drawable;
        ending->angle = 0;
        actor->base.stepDone = 1;
    }
}

void Axe_RecoverRotation(struct ChaseActor *actor, s32 elapsed);

static inline s32 FoldAngle(s32 a)
{
    if (a > 128)
        return a - 256;
    if (a < -128)
        return a + 256;
    return a;
}

#define AXE_TILT_LIMIT     48 /* angle units from upright before the swing recovers */
#define AXE_TILT_FRAMES    42 /* frames of tilting before recovery may start */
#define AXE_TILT_AIM_ANGLE 32 /* offset of the tilt direction from the saved heading */

void Axe_TiltRotation(struct ChaseActor *actor, s32 elapsed)
{
    struct Axe *axe = actor->base.context;
    struct RotatingDrawable *drawable = actor->base.drawable;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        drawable->flags |= 2;
        axe->savedAngle = actor->base.tracking.heading;
    }
    if (abs(FoldAngle(drawable->angle)) > AXE_TILT_LIMIT) {
        if (elapsed > AXE_TILT_FRAMES) {
            RotationPhase_Change(actor, Axe_RecoverRotation, 50);
        }
    } else {
        if ((FoldAngle(AXE_TILT_AIM_ANGLE - axe->savedAngle)) < 0) {
            drawable->angle -= 2;
        } else {
            drawable->angle += 2;
        }
    }
}

s32 Mod(s32, s32);

void Axe_SpawnHeadingBurst(struct ChaseActor *actor, s32 count);

void Axe_FinishRotation(struct ChaseActor *actor, s32 elapsed);

void Axe_RecoverRotation(struct ChaseActor *actor, s32 elapsed)
{
    struct Axe *state = actor->base.context;
    struct RotatingDrawable *drawable = actor->base.drawable;
    s32 angle;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        drawable->flags |= 2;
        state->acceleration = 4;
        Sound_PlaySong(0x1E5);
    }
    if ((NormalizeAngle(32 - state->savedAngle)) < 0) {
        u32 step = state->acceleration + drawable->angle;
        drawable->angle = step;
    } else
        drawable->angle -= state->acceleration;
    if (Mod(elapsed, 4) == 0)
        state->acceleration += 4;
    angle = NormalizeAngle(drawable->angle);
    Axe_EmitMotionTrail(actor);
    {
        s32 magnitude = angle;
        if (magnitude < 0)
            magnitude = -magnitude;
        if (magnitude > 96) {
            RotationPhase_Change(actor, Axe_FinishRotation, 51);
            state->flags = RotationPhase_Mask(&state->flags, ~AXE_FLAG_SLAM_ATTACK);
            state->shakeStrength = 32;
            Axe_SpawnHeadingBurst(actor, 8);
        }
    }
}

void Axe_ResetRotation(struct ChaseActor *actor);

static inline u16 ClearRotationFlag(u16 *flags, u32 mask)
{
    return mask & *flags;
}

void Axe_FinishRotation(struct ChaseActor *actor, s32 elapsed)
{
    struct Axe *axe = actor->base.context;
    struct RotatingDrawable *drawable = actor->base.drawable;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        drawable->flags |= 2;
        axe->shakeFrames = 40;
        Sound_PlaySong(0x1E3);
        actor->base.placementFlags = ClearRotationFlag(&actor->base.placementFlags, ~0x1000);
    }
    if (Mod(elapsed, 6) == 0) {
        u32 mask = 32;
        mask |= actor->base.reactionFlags;
        actor->base.reactionFlags = mask;
    }
    if (elapsed > 80)
        RotationPhase_Change(actor, Axe_ResetRotation, 52);
}

// confidence=low: saves the player position and turns the axe before the attack callback.

void Axe_UpdateTargetLunge(struct ChaseActor *a, s32 frame);

void Axe_UpdateTargetWindup(struct ChaseActor *actor, s32 elapsed)
{
    struct Axe *state = actor->base.context;
    struct RotatingDrawable *drawable = actor->base.drawable;
    s32 magnitude;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        drawable->flags |= 2;
        state->savedAngle = actor->base.tracking.heading;
        state->target.world = gPlayers[0]->body.position;
        state->flashStartRequest = 1;
        Sound_PlaySong(0x16F);
    }
    magnitude = NormalizeAngle(drawable->angle);
    if (magnitude < 0)
        magnitude = -magnitude;
    if (magnitude > 48) {
        s32 delay;
        if (actor->base.health <= state->halfHealth)
            delay = state->delay >> 1;
        else
            delay = state->delay;
        if (elapsed > delay) {
            SceneActorChase_SetControl(actor, Axe_UpdateTargetLunge, 0x36);
        }
    } else {
        s32 step;
        if (actor->base.health <= state->halfHealth)
            step = state->turnStep;
        else
            step = state->turnStep >> 1;
        if (step <= 0)
            step = 1;
        if (NormalizeAngle(32 - state->savedAngle) < 0)
            drawable->angle -= step;
        else
            drawable->angle += step;
    }
}

// confidence=low: launches toward the player and brakes sprite rotation on arrival.

s32 Div(s32, s32);

struct S080FB958;

void Axe_SetTrailPalette(struct ChaseActor *actor, const void *palette, u32 index);

static inline s32 Axe_ShiftSigned(s32 v)
{
    return v >= 0 ? v >> 6 : -(-v >> 6);
}

static inline void Axe_DeltaFromPlayer(struct Player **players, struct ContactPosition *delta,
                                       struct ContactPosition *position)
{
    struct ContactPosition *player = &(*players)->body.position;
    delta->x = player->x - position->x;
    delta->y = player->y - position->y;
    delta->z = player->z - position->z;
}

void Axe_UpdateTargetLunge(struct ChaseActor *actor, s32 frame)
{
    struct Axe *state = actor->base.context;
    struct RotatingDrawable *sprite = actor->base.drawable;
    u8 entered = SceneActorControl_TakeFlag(&actor->base.controlEntered);
    s32 angle;
    u32 *flags = &actor->base.statusFlags;
    if (entered) {
        struct ContactPosition delta;
        sprite->flags |= 2;
        state->acceleration = 2;
        Axe_DeltaFromPlayer(gPlayers, &delta, &actor->base.body.position);
        if (actor->base.health <= (state->halfHealth)) {
            actor->base.secondaryMotion.x = Div(delta.x, 44);
            actor->base.secondaryMotion.y = 44;
            actor->base.secondaryMotion.z = Div(delta.z, 44);
        } else {
            actor->base.secondaryMotion.x = Axe_ShiftSigned(delta.x);
            actor->base.secondaryMotion.y = 64;
            actor->base.secondaryMotion.z = Axe_ShiftSigned(delta.z);
        }
        state->unknownEB3 = 0;
        {
            u32 *entryFlags = &actor->base.statusFlags;
            u32 mask = ~0x100000;
            *entryFlags &= mask;
            Axe_SetTrailPalette(actor, state->redPalette, AXE_RED_TRAIL_PALETTE);
            Sound_PlaySong(0x1E5);
            flags = entryFlags;
        }
    }
    actor->base.body.position.y += actor->base.heightOffset;
    if (NormalizeAngle(32 - state->savedAngle) < 0)
        sprite->angle += state->acceleration;
    else
        sprite->angle -= state->acceleration;
    angle = NormalizeAngle(sprite->angle);
    Axe_EmitMotionTrail(actor);
    if (frame <= 27) {
        if (!Mod(frame, 10))
            state->acceleration += 4;
    } else {
        s32 magnitude = angle;
        if (magnitude < 0)
            magnitude = -magnitude;
        if (magnitude <= 95)
            state->acceleration = 8;
        else
            state->acceleration = 0;
    }
    if (Flags_MaskedWord(0x10, flags)) {
        state->flashStopRequest = 1;
        RotationPhase_Change(actor, Axe_FinishRotation, 0x33);
        {
            u16 k1 = AXE_FLAG_LUNGE_ATTACK;
            state->flags &= ~k1;
        }
        state->shakeStrength = 64;
        Axe_SpawnHeadingBurst(actor, 14);
    }
}

void Axe_ResetRotation(struct ChaseActor *actor)
{
    struct Axe *axe = actor->base.context;
    struct RotatingDrawable *drawable = actor->base.drawable;
    s32 angle;
    u8 *timer;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        drawable->flags |= 2;
        axe->easeFrames = 30;
    }
    angle = NormalizeAngle(drawable->angle);
    if (angle > 0) {
        timer = &axe->easeFrames;
        drawable->angle -= Div(angle, *timer);
    } else {
        s32 magnitude = angle;
        if (magnitude < 0)
            magnitude = -magnitude;
        timer = &axe->easeFrames;
        drawable->angle += Div(magnitude, *timer);
    }
    --*timer;
    if (axe->easeFrames == 0) {
        Axe_SetTrailPalette(actor, axe->blackPalette, AXE_BLACK_TRAIL_PALETTE);
        actor->base.stepDone = 1;
    }
}

void SceneActorAnimation_SelectProfileEntry(struct RoomActor *, s32);

// A bool8 (u8) result from an inline helper keeps the materialised 0/1 and

// the second test; an int result gets jump-threaded away.

void Axe_OnAnimationReset(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered))
        SceneActorAnimation_SelectProfileEntry(actor, 1);
}

// A bool8 (u8) result from an inline helper keeps the materialised 0/1 and

// the second test; an int result gets jump-threaded away.

void Axe_BeginProfileEntry(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        actor->base.animationDurationScale = 1;
        SceneActorAnimation_SelectProfileEntry(actor, 0);
    }
}

// confidence=low: turns one octant toward the requested direction on animation ticks.

void Axe_GetDirectionalFrame(u16 x, s32 *a, s32 *b);

static inline void Select(struct RoomActor *actor, u32 selection, u32 variant, u32 flags)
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

void Anim_SetDurationScale(void *, u32);

void Anim_SetFrameDurationScale(void *, u32);

// confidence=low: turns one octant toward the requested direction on animation ticks.

void Axe_UpdateTurnAnimation(struct RoomActor *actor, u32 events)
{
    u8 *direction = (u8 *)&actor->body;
    struct DisplaySequenceState *sequence;
    if (SceneActorControl_TakeFlag(&actor->controlEntered)) {
        s32 current = ((actor->body.direction + 0x70) >> 5) & 7;
        s32 target = ((actor->nextDirection + 0x70) >> 5) & 7;
        if (current == target) {
            actor->body.direction = actor->nextDirection;
            SceneActorChase_SetControl(actor, actor->onStanding, 0);
            actor->stepDone = 1;
            return;
        }
        target -= 8;
        {
            s32 k1 = 4;
            if (((u8)((current - target) & 7)) <= k1) {
                u32 *p = &actor->behaviorFlags;
                u32 mask = ~0x10000;
                *p &= mask;
            } else {
                u32 mask = 0x10000;
                actor->behaviorFlags |= mask;
            }
        }
    }
    sequence = &((struct SceneActorAnimationSequenceDrawable *)actor->drawable)->sequence;
    {
        u16 *scale;
        if (SceneActorChase_QueryMotionFlags((void *)actor, 0xA02F)) {
            actor->animationDurationScale = 64;
            scale = &actor->animationDurationScale;
        } else {
            u16 value = actor->animationDurationScale;
            scale = &actor->animationDurationScale;
            if (!value)
                *scale = 64;
        }
        if (!actor->drawableKind)
            Anim_SetDurationScale(
                &((struct SceneActorAnimationSequenceDrawable *)actor->drawable)->sequence, *scale);
        else
            Anim_SetFrameDurationScale(
                &((struct SceneActorAnimationTileDrawable *)actor->drawable)->tile, *scale);
    }
    if (events & 4) {
        struct SceneActorProfileEntry *entry =
            SceneActorProfiles_GetEntryAddress(actor->profileId, actor->profileMode, 1);
        u32 variant;
        u32 flags;
        SceneActorChase_SetControl(actor, actor->onEntry, 2);
        if (Flags_MaskedWord(0x10000, &actor->behaviorFlags))
            direction[9] += 32;
        else
            direction[9] -= 32;
        Axe_GetDirectionalFrame(direction[9], &variant, &flags);
        sequence->frameCount = 0;
        Select(actor, entry->value, variant, flags);
    }
}

static inline u16 Flag(struct RoomActor *actor, u16 mask)
{
    u16 *p = &actor->reactionFlags;
    return *p = mask | *p;
}

// confidence=low: selects the axe actor's waiting animation and marks the wait complete after 60 ticks.

void Axe_UpdateWaitingAnimation(struct RoomActor *actor, s32 frame)
{
    struct SceneActorProfileEntry *entry =
        SceneActorProfiles_GetEntryAddress(actor->profileId, actor->profileMode, 11);
    u32 variant, flags;
    if (actor->controlEntered)
        actor->controlEntered = 0;
    Axe_GetDirectionalFrame(actor->body.direction, &variant, &flags);
    Select(actor, entry->value, variant, flags);
    if (frame <= 29)
        Flag(actor, 32);
    if (frame > 59)
        actor->stepDone = 1;
}

// confidence=low: converges saved motion, then enables the axe recovery behavior.

void Axe_ClearForcedMovement(struct ChaseActor *s);

void Axe_ResetMovementFlags(struct ChaseActor *actor);

static inline void SetFlags(struct ChaseActor *a, u32 m)
{
    u32 v = m;
    v |= a->base.motionFlags;
    a->base.motionFlags = v;
}

void Axe_ConvergeRecoveryMotion(struct ChaseActor *actor)
{
    struct Axe *context = actor->base.context;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        SetFlags(actor, 0x20);
        SceneActorAnimation_SelectProfileEntry(&actor->base, 3);
        Axe_ClearForcedMovement(actor);
        Axe_ResetMovementFlags(actor);
    }
    if (SceneActorDisplacement_Step(&actor->base)) {
        SceneActorStagger_Finish(actor);
        SceneActorChase_SetStatusFlags(actor, 0x100000);
        Axe_ResetMovementFlags(actor);
        WordFlags_Set(AXE_FLAG_WANDERING, &context->flags);
        actor->group.common.gate.counter = actor->group.common.gate.duration;
        SceneActorTerrain_EnterState(actor, 0, 2, AXE_BEHAVIOR_DECELERATING_ROUTE);
    }
}

void ActorShadow_Disable(void *);

void Axe_UpdateTwinColliders(struct ChaseActor *actor);

void Axe_RemoveTwin(struct ChaseActor *actor);

static inline u8 HasAuxiliary(const struct Axe *state)
{
    return state->twinSprite.active != 0;
}

// confidence=low: spins the auxiliary axe after damage and releases it after 30 frames.

void Axe_UpdateDamageSpin(struct ChaseActor *actor, s32 frame)
{
    struct SceneActorRegistryControlGroup *group = &actor->group.common;
    struct Axe *context = actor->base.context;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        struct Axe *state = actor->base.context;
        struct SceneActorRegistryControl *control = &group->control;
        u32 *field = &actor->base.behaviorFlags;
        u32 mask = ~0x141C0;
        *field &= mask;
        control->targetId = 0;
        control->field14 = 0;
        control->timer = 0;
        SceneActorAnimation_SelectProfileEntry((void *)actor, 3);
        Sound_PlaySong(318);
        actor->base.colliderA.responseValue = 0;
        ActorStatus_ClearDrawableFlags(actor, 1);
        SceneActorTerrain_EnterState(actor, 3, 0, 0);
        actor->base.attachmentTimer = 0;
        if (HasAuxiliary(state)) {
            state->twinSprite.flags |= 2;
            state->twinFlags = 0;
            state->trailHeading = 0;
            state->trailPosition = state->twinSprite.position;
            state->trailAngle = state->twinStartAngle;
            state->trailSpinRate = 4;
            ActorShadow_Disable(state->twinShadow);
            state->twinSprite.flags = 1;
        }
        state->flashResetRequest = 1;
        state->reactionHoldTimer = 0;
    }
    if (context->reactionHoldTimer) {
        --context->reactionHoldTimer;
        HalfwordFlags_Set(0x20, &actor->base.reactionFlags);
    }
    if (context->twinSprite.active) {
        u32 previous = context->trailAngle;
        s32 next = previous - context->trailSpinRate;
        context->trailAngle = next;
        if ((s32)previous < next)
            Sound_PlaySong(361);
        if (frame & 1 && context->trailSpinRate <= 19)
            context->trailSpinRate++;
        Axe_EmitTrailSprite(actor, &context->trailPosition, context->trailAngle);
        Axe_UpdateTrailColliders(actor);
        Axe_UpdateTwinColliders(actor);
        if (frame > 30)
            Axe_RemoveTwin(actor);
    }
}

void Axe_ReleaseAndIdle(struct ChaseActor *actor)
{
    Axe_RemoveTwin(actor);
    SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0x10);
    Chase_SetBehavior(actor, AXE_ACTION_RELOCATE);
}

void *Bestiary_GetEntryForActor(u32, u32);

void Bestiary_UnlockEntry(void *);

void SceneActorBehavior_CallDropScript(struct RoomActor *);

void SceneActorPlacement_PlayCategoryEventSound(struct ChaseActor *);

u8 Sprite_BlinkUntilExpired(void *, s32, s32, s32);

void CpuSet(const void *, void *, u32);

static inline s32 Scale_UpdateDefeat(s32 x)
{
    s32 result;
    if (x >= 0)
        result = x >> 12;
    else
        result = -(-x >> 12);
    return result;
}

void Axe_UpdateDefeat(struct ChaseActor *actor, s32 frame)
{
    struct {
        u32 zero;
        s32 values[8];
    } buf;
    struct ContactPosition range;
    struct ContactPosition offset;
    struct ContactPosition position;
    struct ScriptUtilityArguments arguments;
    struct Axe *context = actor->base.context;
    struct DisplaySequenceSprite *drawable = actor->base.drawable;
    u16 script;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        SceneActorAnimation_SelectProfileEntry(actor, 10);
        SceneActorPlacement_PlayCategoryEventSound(actor);
        (&actor->base.colliderB)->flags |= CONTACT_COLLIDER_DISABLED;
        (&actor->base.colliderA)->flags |= CONTACT_COLLIDER_DISABLED;
        {
            u32 mask = 0x800;
            actor->base.placementFlags = mask | actor->base.placementFlags;
        }
        context->sparkStep = 0;
        Axe_RemoveTwin(actor);
    }
    if (Mod(frame, 2) == 0) {
        range.x = 60;
        range.y = 60;
        range.z = 40;
        position = actor->base.body.position;
        MonsterInit_ClearPosition(&buf.zero, &offset);
        switch (context->sparkStep) {
            case 0:
                offset.x = -120;
                offset.z = -120;
                context->sparkStep++;
                Sound_PlaySong(0x16E);
                break;
            case 1:
                offset.x = -75;
                offset.z = -75;
                context->sparkStep++;
                break;
            case 2:
                offset.x = -30;
                offset.z = -30;
                context->sparkStep++;
                break;
            case 3:
                offset.x = 15;
                offset.z = 15;
                context->sparkStep++;
                break;
            case 4:
                offset.x = 60;
                offset.z = 60;
                context->sparkStep = 0;
                break;
        }
        position.x = (Scale_UpdateDefeat(offset.x * gSineTable[(drawable->attribute + 64) & 255])) +
                     (Scale_UpdateDefeat(offset.z * gSineTable[drawable->attribute])) + position.x;
        position.z = (Scale_UpdateDefeat(-(offset.x * gSineTable[drawable->attribute]))) +
                     (Scale_UpdateDefeat(offset.z * gSineTable[(drawable->attribute + 64) & 255])) +
                     position.z;
        SparkParticle_Spawn(&position, 2, &range, 0, 0, 22, 2, 1);
    }
    if (!Sprite_BlinkUntilExpired(actor->base.drawable, frame, 10, 30))
        return;
    actor->base.stepDone = 1;
    SceneActorBehavior_CallDropScript((void *)actor);
    script = (u16)actor->base.defeatScript;
    if (script) {
        buf.values[0] = actor->base.body.position.x;
        buf.values[1] = actor->base.body.position.y;
        buf.values[2] = actor->base.body.position.z;
        buf.values[3] = actor->base.scriptArguments[0];
        buf.values[4] = actor->base.scriptArguments[1];
        buf.values[5] = actor->base.scriptArguments[2];
        buf.values[6] = actor->base.hitOwners;
        buf.values[7] = actor->base.body.id;
        arguments.count = 8;
        arguments.values = buf.values;
        Script_Call(script, &arguments);
    }
    if (!SceneActorChase_QueryMotionFlags(actor, 0x4000) && (u32)(actor->base.category - 11) > 2)
        Bestiary_UnlockEntry(
            Bestiary_GetEntryForActor(actor->base.category, actor->base.paletteOffset));
    Bestiary_UnlockEntry(Bestiary_GetEntryForActor(actor->base.category, context->variant));
    actor->base.attachmentTimer = 0;
    SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
    SceneActorTerrain_EnterState(actor, 1, 0, 2);
}

static inline s32 Normalize(s32 a)
{
    s32 r = a;
    if (a > 128)
        r -= 256;
    else if (a < -128)
        r += 256;
    return r;
}

static inline void Polar(struct ContactPosition *v, s32 angle, s32 radius)
{
    v->x = Scale(gSineTable[(angle + 64) & 255] * radius);
    v->y = 0;
    v->z = Scale(gSineTable[angle & 255] * radius);
}

static inline s32 Abs(s32 x)
{
    s32 result = x;
    if (result < 0)
        result = -result;
    return result;
}

static inline s32 Eighth(s32 x)
{
    s32 result;
    if (x >= 0)
        result = x >> 3;
    else
        result = -(-x >> 3);
    return result;
}

static inline void FromPlayer(struct Player **players, struct ContactPosition *out,
                              struct ChaseActor *owner)
{
    const struct ContactPosition *target = &(*players)->body.position;
    const struct ContactPosition *actor = &owner->base.body.position;
    out->x = actor->x - target->x;
    out->y = actor->y - target->y;
    out->z = actor->z - target->z;
}

static inline void ToPlayer(struct Player **players, struct ContactPosition *out,
                            const struct ContactPosition *actor)
{
    const struct ContactPosition *target = &(*players)->body.position;
    out->x = target->x - actor->x;
    out->y = target->y - actor->y;
    out->z = target->z - actor->z;
}

void Axe_UpdatePursuit(struct ChaseActor *actor)
{
    struct ContactPosition delta;
    struct ContactPosition velocity;
    struct Axe *context = actor->base.context;
    s32 angle, step;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        *(u32 *)actor->base.drawable |= 2;
        context->distance = 512;
    }
    Axe_EmitMotionTrail(actor);
    if (context->distance > actor->base.tracking.distance) {
        s32 difference;
        FromPlayer(gPlayers, &delta, actor);
        angle = Math_Atan2(delta.x, delta.z);
        difference = Normalize(((angle + 64) & 255) - actor->base.body.direction);
        if (difference < 0)
            difference = -difference;
        if (difference <= 63)
            angle += 64;
        else
            angle += 192;
        angle &= 255;
        step = Div(32, 8);
        if (step <= 0)
            step = 2;
    } else {
        s32 difference, magnitude;
        ToPlayer(gPlayers, &delta, &actor->base.body.position);
        angle = Math_Atan2(delta.x, delta.z);
        magnitude = Abs(Normalize(angle - actor->base.body.direction));
        {
            s32 result = Eighth(magnitude);
            step = result;
            if (result <= 0)
                result = 2;
            step = result;
        }
    }
    if (Normalize(angle - actor->base.body.direction) > 0)
        actor->base.body.direction += step;
    else
        actor->base.body.direction -= step;
    Polar(&velocity, actor->base.body.direction, 32);
    ((struct DisplaySequenceSprite *)actor->base.drawable)->attribute =
        159 - actor->base.body.direction;
    actor->base.body.motion = velocity;
    actor->base.stateTimer++;
}

// Remaining: counter offset is kept in sb across Mod rather than rematerialized at the final store.

void Axe_Drift(struct ChaseActor *actor)
{
    struct Axe *state = actor->base.context;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered))
        RotationPhase_Change(actor, actor->base.onEntry, 2);
    actor->base.body.motion.x += state->driftMotion.x;
    actor->base.body.motion.z += state->driftMotion.z;
    if (Mod(actor->base.stateTimer, 4) == 0) {
        state->driftMotion.x >>= 1;
        state->driftMotion.z >>= 1;
    }
    if (actor->base.stepDone) {
        Chase_SetBehavior(actor, AXE_ACTION_HOVER);
    } else {
        ++actor->base.stateTimer;
    }
}

u8 Axe_PickAttack(void *);

void Axe_UpdateVanish(void);

// confidence=low: speed and phase duration depend on remaining health.

void Axe_UpdateHealthPacedMotion(struct ChaseActor *actor)
{
    struct Axe *context = actor->base.context;
    s32 speed;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered))
        SceneActorChase_SetControl(actor, actor->base.onStanding, 0);
    if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque) && Axe_PickAttack(actor))
        return;
    if (actor->base.health <= context->halfHealth) {
        speed = 8;
        if ((s32)actor->base.stateTimer > 400) {
            SceneActorChase_SetControl(actor, Axe_UpdateVanish, 35);
            SceneActorTerrain_EnterState(actor, 0, 0, AXE_ACTION_RELOCATE);
            return;
        }
    } else if (actor->base.health <= context->threeQuarterHealth) {
        speed = 6;
        if ((s32)actor->base.stateTimer > 500) {
            SceneActorChase_SetControl(actor, Axe_UpdateVanish, 35);
            SceneActorTerrain_EnterState(actor, 0, 0, AXE_ACTION_RELOCATE);
            return;
        }
    } else {
        speed = 4;
        if ((s32)actor->base.stateTimer > 600) {
            SceneActorTerrain_EnterState(actor, 0, 0, AXE_ACTION_RELOCATE);
            return;
        }
    }
    Polar(&actor->base.body.motion, actor->base.tracking.heading, speed);
    actor->base.stateTimer++;
}

struct AxeFlags16 {
    u16 bits : 16;
};

void Axe_UpdateCollapsePhase(struct ChaseActor *actor)
{
    u32 flag;
    if (Chase_TakeArrived(actor)) {
        SceneActorChase_SetControl(actor, Axe_UpdateVanish, 0x23);
        flag = 0x1800;
        flag |= actor->base.placementFlags;
        actor->base.placementFlags = flag;
    }
    if (actor->base.stepDone) {
        struct AxeFlags16 *flags = (void *)&actor->base.placementFlags;
        u32 mask = ~0x1800;
        flags->bits &= mask;
        SceneActorChase_SetControl(actor, actor->base.onStanding, 0);
        Chase_SetBehavior(actor, AXE_ACTION_CIRCLE);
    } else {
        actor->base.stateTimer++;
    }
}

void Axe_Hover(struct ChaseActor *actor)
{
    struct Axe *control = actor->base.context;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        SceneActorChase_SetControl(actor, actor->base.onStanding, 0);
        control->hoverPhase = 0;
    }
    if ((s32)actor->base.stateTimer > 60)
        Chase_SetBehavior(actor, AXE_ACTION_CIRCLE);
    ++actor->base.stateTimer;
}

static void *sAxeActionHandlers[] = {
    Axe_Hover,
    Axe_Drift,
    Axe_UpdatePursuit,
    Axe_UpdateHealthPacedMotion,
    Axe_UpdateCollapsePhase,
};

void Axe_InitMotionTable(struct ChaseActor *actor)
{
    actor->base.actionCallbacks = sAxeActionHandlers;
}

void Axe_UpdateHoverHeight(struct ChaseActor *actor)
{
    struct Axe *context = actor->base.context;
    if (!(SceneActorChase_QueryMotionFlags(actor, 0x8000))) {
        u32 y = (Scale(gSineTable[context->hoverPhase] << 5)) + 220;
        y += (u16)gPlayers[0]->body.position.y;
        actor->base.body.position.y = y;
        context->twinSprite.position.y = y;
        context->hoverPhase += 2;
    }
}

u8 *Path_GetPointData(u8 *);

/* Pick a random point of the home route other than the current one. */

void Axe_SelectRandomRoutePoint(struct ChaseActor *actor)
{
    struct SceneActorRegistryRoute *route = &actor->group.homeRoute;
    u8 index;

    gRandomIndex = (gRandomIndex + 1) & 0x3FF;
    index = Mod(*(gRandomTable + gRandomIndex), route->definition->pointCount);
    if (index == route->pointIndex)
        index = Mod(index + 1, route->definition->pointCount);
    route->pointIndex = index;
    route->pointPhase = 0;
    route->point = (void *)(Path_GetPointData((u8 *)route->definition) + (route->pointIndex << 3));
}

void SceneActorCollision_InitBody(struct ChaseActor *, void *, void *, void *, void *);

void Axe_OnBodyContact(void);

void Axe_OnAttackColliderContact(void);

void Axe_InitColliders(struct ChaseActor *actor)
{
    struct Axe *axe = actor->base.context;
    struct ContactPackedVector bodySize, bodyOff, atkSize, atkOff;
    s32 i;
    u16 attackMask = 0x2401;
    u32 k;
    bodySize.x = 0x18;
    bodySize.y = 0x46;
    bodySize.z = 0x18;
    bodyOff.x = 0;
    bodyOff.y = 0;
    bodyOff.z = 0;
    SceneActorCollision_InitBody(actor, &bodySize, &bodyOff, Axe_OnBodyContact, actor);
    for (i = 0; i < 2; i++) {
        Collider_Init(&axe->extraBody[i], actor->base.body.id, 0x4001, 0, 16, &bodySize, &bodyOff);
        Collider_SetBodyProperties(&axe->extraBody[i], SceneActorCollision_BodyPower(actor),
                                   SceneActorCollision_BodyAttributes(actor),
                                   SceneActorCollision_BodyWeakness(actor));
        Collider_SetPosition(&axe->extraBody[i], &actor->base.body.position, 0);
        Collider_SetCallback(&axe->extraBody[i], Axe_OnBodyContact, actor);
        Collider_Refresh(&axe->extraBody[i]);
    }
    atkSize.x = 0x18;
    atkSize.y = 0x40;
    atkSize.z = 0x18;
    atkOff.x = 0;
    atkOff.y = 0;
    atkOff.z = 0;
    Collider_Init(&actor->base.colliderB, actor->base.body.id, attackMask, 0, 16, &atkSize, &atkOff);
    {
        u16 power = actor->base.attacks.power[0];
        u16 knockback = actor->base.attacks.knockback[0];
        u32 attributes = actor->base.attacks.attributes[0];
        u16 invincibilityFrames = actor->base.attacks.invincibilityFrames[0];
        Collider_SetAttackProperties(&actor->base.colliderB, power, knockback, 0, attributes, invincibilityFrames);
    }
    Collider_SetPosition(&actor->base.colliderB, &actor->base.body.position, 0);
    Collider_SetCallback(&actor->base.colliderB, Axe_OnAttackColliderContact, actor);
    k = 0x24010000;
    for (i = 0; i < 2; i++) {
        Collider_Init(&axe->extraAttack[i], actor->base.body.id, k >> 16, 0, 16, &atkSize, &atkOff);
        {
            u16 power = actor->base.attacks.power[0];
            u16 knockback = actor->base.attacks.knockback[0];
            u32 attributes = actor->base.attacks.attributes[0];
            u16 invincibilityFrames = actor->base.attacks.invincibilityFrames[0];
            Collider_SetAttackProperties(&axe->extraAttack[i], power, knockback, 0, attributes, invincibilityFrames);
        }
        Collider_SetPosition(&axe->extraAttack[i], &actor->base.body.position, 0);
        Collider_SetCallback(&axe->extraAttack[i], Axe_OnAttackColliderContact, actor);
    }
}

s32 Axe_GetActorCategory(void)
{
    return 4;
}

void Axe_SetMovementEndpoints(struct ChaseActor *actor, struct ContactPosition *end)
{
    struct Axe *context = actor->base.context;
    context->curveStart = actor->base.body.position;
    context->curveEnd = *end;
    context->curveTime = 0;
}

u8 Axe_StepCurveMotion(struct ChaseActor *actor)
{
    struct Axe *context = actor->base.context;
    struct ContactPosition start, end;
    start = context->curveStart;
    start.y = 0;
    end = context->curveEnd;
    end.y = 0;
    MovementCurve_InterpolatePosition(&actor->group.route->origin, &start, &end, 1,
                                      context->curveTime, 0, context->curve);
    if (context->curveTime > 1023)
        return 1;
    context->curveTime += 128;
    return 0;
}

s32 SceneActorProfiles_FindOrAdd(u32, u32);

void Axe_InitProfile(struct ChaseActor *actor)
{
    actor->base.profileId = SceneActorProfiles_FindOrAdd(actor->base.category, 0);
}

extern const u8 gSourceFileAxcomC[];

void Axe_InitHoverState(struct ChaseActor *actor)
{
    struct Axe *context = actor->base.context;
    // concession-ok(const-local): The CpuSet position clears use the same fixed source word.
    u32 zero;
    context->curveTime = 0;
    context->hoverPhase = 0;
    context->hoverEnabled = 1;
    context->curve = 0;
    context->flags = actor->base.saved.privateFlags;
    context->target.world = gPlayers[0]->body.position;
    MonsterInit_ClearPosition(&zero, &context->curveStart);
    MonsterInit_ClearPosition(&zero, &context->curveEnd);
    MonsterInit_ClearPosition(&zero, &context->driftMotion);
    Memory_Clear(actor->group.destination, 8);
    SceneActorReaction_ResetResponseState(&actor->group.response, gSourceFileAxcomC, 0xD4);
    SceneActorAnimation_SelectDirectionalEntry((void *)actor, 0);
}

void Axe_ResetMovementFlags(struct ChaseActor *actor)
{
    struct Axe *context = actor->base.context;
    u32 statusMask = 0x100000;
    u32 *flags;
    u32 mask;
    actor->base.statusFlags |= statusMask;
    flags = &context->flags;
    mask = ~0x11;
    *flags = *flags & mask;
    actor->base.colliderA.flags &= ~CONTACT_COLLIDER_DISABLED;
}

void Axe_GetDirectionalFrame(u16 angle, s32 *frame, s32 *mirrored)
{
    s32 octant = ((angle + 0x70) >> 5) & 7;
    s32 flip;
    if (octant > 4) {
        *frame = 8 - octant;
        flip = 1;
    } else {
        *frame = octant;
        flip = 0;
    }
    *mirrored = flip;
}

void Axe_SetMovementEndpoints(struct ChaseActor *actor, struct ContactPosition *end);

u8 Axe_StepCurveMotion(struct ChaseActor *actor);

static inline void Fill_BeginMoveToPosition(void *dst, u32 *fill, u32 v)
{
    *fill = v;
    CpuSet(fill, dst, 0x05000002);
}

void Axe_BeginMoveToPosition(struct ChaseActor *actor, struct ContactPosition *target)
{
    struct Axe *context = actor->base.context;
    u32 stack[3];
    struct ContactPosition *delta;
    Axe_SetMovementEndpoints(actor, target);
    Axe_StepCurveMotion(actor);
    Chase_SetBehavior(actor, AXE_ACTION_DRIFT);
    delta = (struct ContactPosition *)(stack + 1);
    Chase_Delta(delta, &actor->base.body.position, target);
    actor->base.nextDirection = Math_Atan2(delta->x, delta->z);
    Fill_BeginMoveToPosition(&context->driftMotion, stack, 0);
}

void Axe_ClearForcedMovement(struct ChaseActor *actor)
{
    u32 *flags;
    u32 mask;
    struct SceneActorChaseTracking *tracking;
    u32 trackingMask;
    SceneActorChase_ClearMotionFlagComponent(actor, 0x100);
    tracking = &actor->base.tracking;
    trackingMask = ~8;
    tracking->flags &= trackingMask;
    flags = &((struct Axe *)actor->base.context)->flags;
    mask = ~AXE_FLAG_WANDERING;
    *flags = *flags & mask;
    actor->group.common.gate.counter = 0;
}

void Axe_SelectRandomRoutePoint(struct ChaseActor *actor);

void Axe_BeginMoveToPosition(struct ChaseActor *actor, struct ContactPosition *target);

struct AxeVec {
    s16 x, y, z;
};

static inline u32 CellIndex(struct AxeVec *p)
{
    s32 x = p->x >> 8, z = p->z >> 8;
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        return 0;
    return gTerrainMap->rows[z] + x;
}

static inline u32 CellHeight(struct AxeVec *position, u32 cell)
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

static inline u32 Flag_UpdateRouteWander(void *base, u32 maskInput, u32 off)
{
    u32 mask = maskInput;
    return off == 0x2D4 ? *(u16 *)((u8 *)base + off) & mask : *(u32 *)((u8 *)base + off) & mask;
}

static inline u8 IsDown(struct ChaseActor *actor)
{
    if (actor && (Flag_UpdateRouteWander(actor, 0x40, 0x2D4) ||
                  Flag_UpdateRouteWander(actor, 0x20000, 0x2D0) || actor->base.health <= 0))
        return 1;
    return 0;
}

static inline u8 HasMark(struct Axe *context)
{
    if (Flag_UpdateRouteWander(context, 0x10, 0xE4C))
        return 1;
    return 0;
}

void Axe_UpdateRouteWander(struct ChaseActor *actor)
{
    struct Axe *context = actor->base.context;
    struct SceneActorChaseGroup *group = &actor->group;
    struct AxeVec targetStorage;
    struct AxeVec *target;
    if (IsDown(actor))
        return;
    if (Flag_UpdateRouteWander(actor, 0x100, 0x2D4))
        return;
    if (!HasMark(context)) {
        group->common.gate.counter = 0;
        return;
    }
    if (group->common.gate.counter) {
        group->common.gate.counter--;
        return;
    }
    Axe_SelectRandomRoutePoint(actor);
    target = &targetStorage;
    targetStorage.x = group->homeRoute.point->x;
    target->z = group->homeRoute.point->z;
    target->y = CellHeight(target, CellIndex(&targetStorage));
    Axe_BeginMoveToPosition(actor, &targetStorage);
    Axe_ClearForcedMovement(actor);
    Axe_ResetMovementFlags(actor);
    SceneActorTerrain_EnterState(actor, 0, 0, AXE_ACTION_PURSUE);
}

// confidence=low: initializes scripted cooldown lengths and the health threshold.

void Axe_InitAttackCooldowns(struct ChaseActor *actor)
{
    struct Axe *state = actor->base.context;
    s32 i;
    s32 health, quarter;
    s16 value;
    s16 *healthField;
    s32 zero;
    if (Script_SeekToKeyword('P')) {
        for (i = 0; i <= 3; i++) {
            state->attackDelays[i] = Script_GetPc() ? Script_GetValue() : 0;
        }
    }
    healthField = &actor->base.health;
    zero = 0;
    for (i = 3;; --i) {
        if (i < 0) {
            quarter = *healthField;
            health = quarter;
            break;
        }
        state->attackCooldowns[i] = zero;
    }
    value = quarter;
    if (value >= 0)
        quarter = value >> 2;
    else
        quarter = -(-value >> 2);
    state->threeQuarterHealth = health - quarter;
}

void Axe_TickCooldowns(struct ChaseActor *actor)
{
    struct Axe *axe = actor->base.context;
    s32 i;
    for (i = 0; i < 4; i++) {
        if (axe->attackCooldowns[i])
            axe->attackCooldowns[i]--;
    }
}

u8 Axe_PickAttack(void *object)
{
    struct ChaseActor *actor = (struct ChaseActor *)object;
    struct Axe *axe = actor->base.context;
    if (actor->base.health <= axe->halfHealth && axe->attackCooldowns[3] == 0) {
        SceneActorTerrain_EnterState(actor, 0, 2, AXE_BEHAVIOR_TWIN);
        return 1;
    }
    if (axe->attackCooldowns[0] == 0 && actor->base.tracking.distance <= 0xFFFE) {
        s32 heading = actor->base.tracking.heading;
        s32 offset = heading - 0xa0;
        s32 magnitude;
        if (offset > 0x80)
            offset = heading - 0x1a0;
        else if (offset < -0x80)
            offset = heading + 0x60;
        magnitude = offset;
        if (magnitude < 0)
            magnitude = -magnitude;
        if (magnitude <= 0x29)
            SceneActorTerrain_EnterState(actor, 0, 2, AXE_BEHAVIOR_SPIN);
        else
            SceneActorTerrain_EnterState(actor, 0, 2, AXE_BEHAVIOR_SLAM);
        return 1;
    }
    if (axe->threeQuarterHealth >= actor->base.health) {
        if (axe->attackCooldowns[1] == 0) {
            SceneActorTerrain_EnterState(actor, 0, 2, AXE_BEHAVIOR_LUNGE);
            return 1;
        }
        if (axe->attackCooldowns[2] == 0) {
            SceneActorTerrain_EnterState(actor, 0, 2, AXE_BEHAVIOR_THROW);
            return 1;
        }
    }
    return 0;
}

void Axe_InitRoutePointHistory(struct ChaseActor *actor)
{
    struct Axe *context = actor->base.context;
    s32 i;
    for (i = 0; i < 3; i++)
        context->recentRoutePoints[i] = AXE_NO_ROUTE_POINT;
    context->recentRoutePointIndex = 0;
}

void Axe_RecordRoutePoint(struct ChaseActor *actor, u32 point)
{
    struct Axe *axe = actor->base.context;
    axe->recentRoutePoints[axe->recentRoutePointIndex] = point;
    axe->recentRoutePointIndex++;
    if (axe->recentRoutePointIndex > 2)
        axe->recentRoutePointIndex = 0;
}

u8 Axe_IsRoutePointRecent(struct ChaseActor *actor, s32 point)
{
    struct Axe *axe = actor->base.context;
    s32 i;
    for (i = 0; i < 3; i++) {
        if ((s8)axe->recentRoutePoints[i] == point)
            return 1;
    }
    return 0;
}

s32 Axe_CanAdvanceHover(struct ChaseActor *actor)
{
    if (!SceneActor_ActionsBlocked(actor)) {
        struct Axe *context = actor->base.context;
        context->target.collision = gPlayers[0]->body.position;
        if (!(SceneActorChase_QueryMotionFlags(actor, 0x100)) &&
            actor->base.tracking.distance < actor->base.tracking.limit)
            goto one;
    }
    return 0;
one:
    return 1;
}

void Axe_OnReaction(void)
{
}

/* The attack flash: shows the flash palette and steps the red of its color 1 through four
 * levels every ten frames, rising while AXE_FLAG_FLASH_RISING is set and falling otherwise;
 * at level 0 the actor's own palette bank comes back. */

void Axe_UpdateAttackFlash(struct ChaseActor *actor)
{
    struct Axe *state = actor->base.context;
    u32 *flags;
    u32 bit;
    u8 stop;
    s32 level;
    u32 clear;
    if (state->flashStartRequest) {
        state->flashLevel = 0;
        state->flashTimer = 0;
        bit = AXE_FLAG_FLASH_RISING;
        state->flags |= bit;
        state->flashStartRequest = 0;
    }
    stop = state->flashStopRequest;
    flags = &state->flags;
    if (stop) {
        {
            u32 bit = AXE_FLAG_FLASH_ACTIVE;
            *flags |= bit;
        }
        *flags &= ~AXE_FLAG_FLASH_RISING;
        state->flashLevel = 3;
        state->flashTimer = 0;
        state->flashStopRequest = 0;
    }
    if (state->flashResetRequest) {
        {
            u32 bit = AXE_FLAG_FLASH_ACTIVE;
            *flags |= bit;
        }
        *flags &= ~AXE_FLAG_FLASH_RISING;
        level = state->flashLevel;
        if (level > 3)
            level = 3;
        else if (level < 0)
            level = 0;
        state->flashLevel = level;
        state->flashTimer = 0;
        state->flashResetRequest = 0;
    }
    if (WordFlags_Has(AXE_FLAG_FLASH_RISING | AXE_FLAG_FLASH_ACTIVE, flags)) {
        ((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->graphics.paletteKey =
            AXE_FLASH_PALETTE;
        ((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->graphics.palette =
            state->flashPalette;
        switch (state->flashLevel) {
            case 0:
                state->flashPalette[1] = 0;
                break;
            case 1:
                state->flashPalette[1] = 16;
                break;
            case 2:
                state->flashPalette[1] = 24;
                break;
            case 3:
                state->flashPalette[1] = 31;
                break;
        }
        if (++state->flashTimer > 9) {
            if (!WordFlags_Has(AXE_FLAG_FLASH_RISING, flags)) {
                if (--state->flashLevel <= 0) {
                    void *graphics =
                        &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)
                             ->graphics;
                    u16 *palette = &actor->base.basePaletteBank;
                    u16 *offset = &actor->base.paletteOffset;
                    AnimData_SelectPaletteBank(graphics, *palette + *offset);
                    clear = ~AXE_FLAG_FLASH_ACTIVE;
                    *flags &= clear;
                    return;
                }
            } else {
                if (state->flashLevel < 3)
                    state->flashLevel++;
            }
            state->flashTimer = 0;
        }
    }
}

void AnimData_SelectPaletteBank(void *, s32);

/* A pulsing flash: color 1 of the flash palette rises and falls through seven steps of ten
 * frames while the flash palette is shown. No caller in this tree. */

void Axe_UpdatePulseFlash(struct ChaseActor *actor)
{
    struct Axe *context;
    context = actor->base.context;
    if (context->flashStartRequest) {
        ((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->graphics.paletteKey =
            AXE_FLASH_PALETTE;
        ((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->graphics.palette =
            context->flashPalette;
        context->flashLevel = 0;
        context->flashTimer = 0;
        context->flashStartRequest = 0;
    }
    if (context->flashStopRequest) {
        void *graphics =
            &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->graphics;
        u16 *palette = &actor->base.basePaletteBank;
        u16 *offset = &actor->base.paletteOffset;
        AnimData_SelectPaletteBank(graphics, *palette + *offset);
        context->flashStopRequest = 0;
        return;
    }
    if (((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->graphics.paletteKey !=
        AXE_FLASH_PALETTE)
        return;
    switch ((s8)context->flashLevel) {
        case 0:
        case 6:
            context->flashPalette[1] = 0;
            break;
        case 1:
        case 5:
            context->flashPalette[1] = 0x10;
            break;
        case 2:
        case 4:
            context->flashPalette[1] = 0x18;
            break;
        case 3:
            context->flashPalette[1] = 0x1F;
            break;
    }
    if ((++context->flashTimer) > 9) {
        if ((s8)context->flashLevel > 5)
            context->flashLevel = 0;
        else
            context->flashLevel += 1;
        context->flashTimer = 0;
    }
}

// confidence=low: fades a palette bank toward another, filling per-channel deltas over duration frames

void Axe_BeginPaletteTransition(void *object, s32 destinationBank, s32 sourceBank, s32 duration)
{
    struct Axe *context = object;
    struct AxePaletteTransition *transition = &context->paletteTransition;
    u16 **bankPointer = &gPaletteBankData;
    s32 destinationOffset = destinationBank * 32;
    u16 *palettes = *bankPointer;
    const u16 *source = &palettes[sourceBank * 16];
    const u16 *destination;
    s32 i;
    u32 mask;
    transition->destinationBank = destinationBank;
    destination = (void *)((u8 *)palettes + destinationOffset);
    for (i = 0; i < 16; i++) {
        s32 color;
        s32 red, green, blue;
        if (transition->remaining != 256)
            color = transition->colors[i];
        else
            color = source[i];
        transition->deltaRed[i] = ((*destination & 31) - (red = color & 31)) << 8;
        transition->deltaGreen[i] = (((*destination >> 5) & 31) - (green = (color >> 5) & 31)) << 8;
        transition->deltaBlue[i] = (((*destination >> 10) & 31) - (blue = (color >> 10) & 31)) << 8;
        transition->deltaRed[i] = Div(transition->deltaRed[i], duration);
        transition->deltaGreen[i] = Div(transition->deltaGreen[i], duration);
        transition->deltaBlue[i] = Div(transition->deltaBlue[i], duration);
        transition->red[i] = red << 8;
        transition->green[i] = green << 8;
        transition->blue[i] = blue << 8;
        destination++;
    }
    transition->remaining = duration;
    mask = AXE_FLAG_PALETTE_TRANSITION;
    context->flags = mask | context->flags;
}

struct S080FB938;

void Axe_BindTrailPalette(struct ChaseActor *actor, const void *palette);

static inline s32 Axe_ChannelValue(s32 value)
{
    return value >= 0 ? value >> 8 : -(-value >> 8);
}

static inline void Axe_BindPalette(struct ChaseActor *actor, struct AxePaletteTransition *p)
{
    struct SceneActorAnimationSequenceDrawable *drawable = actor->base.drawable;
    drawable->graphics.palette = p->colors;
    Axe_BindTrailPalette(actor, p->colors);
}

static inline u32 Axe_ReadBindingFlags(u32 *const *flags, u32 mask)
{
    return **flags & mask;
}

static inline s16 *Axe_UpdateRedSlot(s16 *const *values, s16 *const *deltas, s32 index)
{
    s16 *slot = &(*values)[index];
    *slot += (*deltas)[index];
    return slot;
}

static inline void Axe_GetPaletteUpdateHandles(s16 **deltas, u32 **flags, s16 **values,
                                               struct ChaseActor *actor,
                                               struct AxePaletteTransition *transition)
{
    *flags = &actor->base.behaviorFlags;
    *values = transition->red;
    *deltas = transition->deltaRed;
}

// confidence=low: advances the palette transition and binds its colors when the actor flags allow it.

u32 Axe_UpdatePaletteTransition(struct ChaseActor *actor)
{
    struct Axe *context;
    struct AxePaletteTransition *p;
    s16 *red;
    s16 *deltaRed;
    s32 i;
    u32 *actorFlags;
    if (SceneActorPlacement_IsUnavailable((void *)actor))
        return 0;
    context = actor->base.context;
    if (!SceneActorChase_Test(Flags_MaskedWord(AXE_FLAG_PALETTE_TRANSITION, &context->flags), ~0))
        return 0;
    p = &context->paletteTransition;
    if (!p->remaining) {
        if (!Flags_MaskedWord(0x02008000, &actor->base.behaviorFlags))
            Axe_BindPalette(actor, p);
        return 1;
    }
    Axe_GetPaletteUpdateHandles(&deltaRed, &actorFlags, &red, actor, p);
    for (i = 0; i < 16; i++) {
        s16 *redSlot;
        redSlot = Axe_UpdateRedSlot(&red, &deltaRed, i);
        p->green[i] += p->deltaGreen[i];
        p->blue[i] += p->deltaBlue[i];
        p->colors[i] = (Axe_ChannelValue(*redSlot)) | ((Axe_ChannelValue(p->green[i])) << 5) |
                       ((Axe_ChannelValue(p->blue[i])) << 10);
    }
    p->remaining--;
    if (!Axe_ReadBindingFlags(&actorFlags, 0x02008000))
        Axe_BindPalette(actor, p);
    if (!p->remaining)
        return 1;
    return 0;
}

void Axe_InitEffectPalettes(struct ChaseActor *actor)
{
    struct Axe *context = actor->base.context;
    struct SceneActorAnimationSequenceDrawable *drawable = actor->base.drawable;
    s32 i = 0;
    const u16 *src = drawable->graphics.palette;
    u16 *red = context->redPalette;
    u16 *black = context->blackPalette;
    u32 zero = 0;
    u32 full = 0x7fff;
    u16 *white = context->whitePalette;

loop: {
    u32 color;
    black[0] = zero;
    red[0] = 0x1f;
    color = 0x7c00;
    red[16] = color;
    white[0] = full;
    white[16] = *src++;
    red++;
    black++;
    white++;
}
    if (++i < 16)
        goto loop;
}

void Axe_BindTrailPalette(struct ChaseActor *actor, const void *palette)
{
    struct Axe *axe = actor->base.context;
    s32 i;
    for (i = 3; i >= 0; i--)
        axe->trail[i].graphics.paletteData = palette;
}

void Axe_SetTrailPalette(struct ChaseActor *actor, const void *palette, u32 paletteKey)
{
    struct Axe *axe = actor->base.context;
    s32 i;
    for (i = 0; i < 4; i++) {
        axe->trail[i].graphics.paletteIndex = paletteKey;
        axe->trail[i].graphics.paletteData = palette;
    }
}

void Axe_InitTrailSprites(struct ChaseActor *owner)
{
    struct Axe *group = owner->base.context;
    s32 i;

    for (i = 0; i < 4; i++) {
        AnimData_Load(&group->trail[i].graphics, 0x5291);
        Sprite_Init(&group->trail[i].sprite, &group->trail[i].graphics, 0);
        group->trail[i].graphics.paletteIndex = AXE_BLACK_TRAIL_PALETTE;
        group->trail[i].graphics.paletteData = group->blackPalette;
        group->trail[i].resource = ScriptProc_Start(0x922e, 0x3f72);
        group->trail[i].sprite.flags = 0x201;
        group->trail[i].lifetime = 0;
    }
    group->nextTrail = 0;
    group->trailSpacing = 2;
}

void Axe_EmitMotionTrail(struct ChaseActor *actor)
{
    struct Axe *axe = actor->base.context;
    s32 phase;
    if (((struct SceneActorControlMotionDrawable *)actor->base.drawable)->flags & 1)
        return;
    phase = Mod(actor->base.frameCounter, axe->trailSpacing);
    if (phase)
        return;
    {
        struct SceneActorControlMotionDrawable *drawable = actor->base.drawable;
        struct DisplaySequenceState *source = &drawable->sequence;
        u16 sequence = source->sequenceId;
        Anim_SetSequence(&axe->trail[axe->nextTrail].sequence,
                         (void *)axe->trail[axe->nextTrail].resource, sequence, axe->variant,
                         phase);
    }
    PlayerCue_StepSequence((void *)&axe->trail[axe->nextTrail].sprite,
                           &axe->trail[axe->nextTrail].sequence);
    axe->trail[axe->nextTrail].sprite.position = actor->base.body.position;
    axe->trail[axe->nextTrail].sprite.flags &= ~1;
    axe->trail[axe->nextTrail].sprite.flags |= 2;
    axe->trail[axe->nextTrail].lifetime = 8;
    {
        struct DirectionalSprite *source = actor->base.drawable;
        axe->trail[axe->nextTrail].sprite.attribute = source->angle;
    }
    {
        struct DirectionalSprite *source = actor->base.drawable;
        axe->trail[axe->nextTrail].sprite.palette = source->scaleX;
    }
    {
        struct DirectionalSprite *source = actor->base.drawable;
        axe->trail[axe->nextTrail].sprite.paletteVariant = source->scaleY;
    }
    if (++axe->nextTrail > 3)
        axe->nextTrail = 0;
}

static inline const void *Axe_TrailResource(struct Axe *context, u32 index)
{
    return context->trail[index].resource;
}

static inline void Axe_CopyTrailScaleY(struct DisplaySequenceSprite *source, struct Axe *row)
{
    row->trail[0].sprite.paletteVariant = source->paletteVariant;
}

static inline u32 Axe_StepSequence(struct DisplaySequenceSprite *owner,
                                   struct DisplaySequenceState *state)
{
    const u16 *command;
    u32 ended;
    {
        u32 offset = DisplaySequence_GetIndex(state) << 1;
        const u16 *table;
        table = state->commands;
        command = (const u16 *)((u32)table + offset);
    }
    owner->frame = *command >> 6;
    {
        union DisplaySequenceControl control;
        u32 bit, first;
        control.raw = state->flags;
        bit = 1;
        first = (u8)(control.raw & bit);
        if (first != (((*command & 0x30) >> 4) & bit))
            owner->flags |= 4;
        else
            owner->flags &= ~4;
    }
    {
        union DisplaySequenceControl control;
        u32 bit, first;
        control.raw = state->flags;
        bit = 2;
        first = (u8)(control.raw & bit);
        if (first != (((*command & 0x30) >> 4) & bit))
            owner->flags |= 8;
        else
            owner->flags &= ~8;
    }
    if (++state->elapsed >= state->duration) {
        state->elapsed = 0;
        if (state->flags & 4) {
            if (state->index == 0) {
                if (state->flags & 8)
                    state->elapsed = state->duration;
                else
                    state->index = state->frameCount - 1;
                ended = 1;
            } else {
                state->index--;
                ended = 0;
            }
        } else {
            if (++state->index >= state->frameCount) {
                if (state->flags & 8) {
                    state->elapsed = state->duration;
                    state->index = state->frameCount - 1;
                } else {
                    state->index = 0;
                }
                ended = 1;
            } else {
                ended = 0;
            }
        }
        command = state->commands + state->index;
        state->frameWeight = DisplaySequence_MaskCommand(DisplaySequence_ReadCommand(command), 15);
        state->duration = (state->frameWeight * (s32)state->speed) >> 6;
        if (state->duration == 0)
            state->duration = 1;
    } else {
        ended = 0;
    }
    return ended;
}

void Axe_EmitTrailSprite(struct ChaseActor *actor, const struct ContactPosition *position,
                                u32 angle)
{
    struct Axe *context = actor->base.context;
    if (((struct DisplaySequenceSprite *)actor->base.drawable)->flags & 1)
        return;
    {
        s32 remainder = Mod(actor->base.frameCounter, context->trailSpacing);
        if (remainder)
            return;
        {
            struct DisplaySequenceState *source =
                &((struct SceneActorControlMotionDrawable *)actor->base.drawable)->sequence;
            u16 selection = source->sequenceId;
            struct AxeTrailSlot *slot = &context->trail[context->nextTrail];
            struct DisplaySequenceState *destination = &slot->sequence;

            Anim_SetSequence(destination, Axe_TrailResource(context, context->nextTrail), selection,
                             context->variant, remainder);
        }
    }
    Axe_StepSequence(&context->trail[context->nextTrail].sprite,
                     &context->trail[context->nextTrail].sequence);
    context->trail[context->nextTrail].sprite.position = *position;
    context->trail[context->nextTrail].sprite.flags &= ~1;
    context->trail[context->nextTrail].sprite.flags |= 2;
    context->trail[context->nextTrail].lifetime = 8;
    context->trail[context->nextTrail].sprite.attribute = angle;
    {
        struct DisplaySequenceSprite *source = actor->base.drawable;
        struct Axe *row =
            (void *)((u8 *)context + context->nextTrail * sizeof(struct AxeTrailSlot));
        row->trail[0].sprite.palette = source->palette;
    }
    {
        struct DisplaySequenceSprite *source = actor->base.drawable;
        struct Axe *row =
            (void *)((u8 *)context + context->nextTrail * sizeof(struct AxeTrailSlot));
        Axe_CopyTrailScaleY(source, row);
    }
    if (++context->nextTrail > 3)
        context->nextTrail = 0;
}

void Axe_TickTrailLifetimes(struct ChaseActor *actor)
{
    struct Axe *axe = actor->base.context;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (axe->trail[i].lifetime != 0) {
            if (--axe->trail[i].lifetime == 0)
                axe->trail[i].sprite.flags |= 1;
        }
    }
}

void Sprite_Remove(void *);

void Axe_RemoveTrailSprites(struct ChaseActor *actor)
{
    struct Axe *axe = actor->base.context;
    s32 i;
    for (i = 0; i < 4; i++) {
        if (axe->trail[i].sprite.active)
            Sprite_Remove(&axe->trail[i].sprite);
    }
}

// Remaining: route index byte uses r3 instead of r2.

struct RoutePointSelection {
    u16 id;
    u8 index, mode;
    u8 *data;
    u16 *entry;
};

struct RouteSelectionPosition {
    s32 x : 16;
    s32 y : 16;
    s32 z : 16;
    s32 pad : 16;
};

void Axe_RecordRoutePoint(struct ChaseActor *actor, u32 x);

u8 Axe_IsRoutePointRecent(struct ChaseActor *, s32);

inline static u32 Random_SelectDistantWaypoint(void)
{
    gRandomIndex = (gRandomIndex + 1) & 1023;
    {
        u32 offset = gRandomIndex * 2;
        const u16 *table = *((typeof(gRandomTable) *)0x0203B400);
        return *((u16 *)(offset + ((u32)table)));
    }
}

void Axe_PickRelocationPoint(struct ChaseActor *actor, struct ContactPosition *out,
                                      struct RouteSelectionPosition *origin, s32 limit)
{
    struct RoutePointSelection route;
    struct RoutePointSelection point;
    struct RouteSelectionPosition delta;
    s32 bestDistance;
    s32 i;
    s32 distance;
    unsigned long long wide;
    s32 bestIndex;
    Route_Start((void *)(&route), ((struct Axe *)actor->base.context)->routeId, 0, 0);
    bestDistance = 0;
    bestIndex = -1;
    for (i = 0; i < (*route.data); i++) {
        point.entry = (u16 *)(Path_GetPointData(route.data) + (i * 8));
        delta = *origin;
        delta.x = point.entry[0] - (*((u16 *)(&delta)));
        {
            u16 z = point.entry[1] - (*(((u16 *)(&delta)) + 2));
            *(((u32 *)(&delta)) + 1) = ((*(((u32 *)(&delta)) + 1)) & 0xffff0000) | z;
        }
        distance = ((*((s16 *)(&delta))) * (*((s16 *)(&delta)))) +
                   ((*(((s16 *)(&delta)) + 2)) * (*(((s16 *)(&delta)) + 2)));
        if ((distance <= limit && (bestDistance < distance)) &&
            (!Axe_IsRoutePointRecent(actor, i))) {
            bestIndex = i;
            bestDistance = distance;
        }
    }

    if (!bestDistance)
        bestIndex = Mod(Random_SelectDistantWaypoint(), *route.data);
    Axe_RecordRoutePoint(actor, bestIndex);
    route.index = bestIndex;
    route.mode = 0;
    route.entry = (u16 *)Path_GetPointData(route.data);
    route.entry = (u16 *)(((u8 *)route.entry) + (route.index * 8));
    out->x = route.entry[0];
    out->y = actor->base.groundHeight;
    out->z = route.entry[1];
}

static inline s32 Burst080FC094_Scale(s32 value)
{
    s32 result;
    if (value >= 0)
        result = value >> 12;
    else
        result = -(-value >> 12);
    return result;
}

// confidence=low: spawns a particle burst at a point offset from the drawable by its heading.

void Axe_SpawnHeadingBurst(struct ChaseActor *actor, s32 count)
{
    struct DisplaySequenceSprite *drawable = actor->base.drawable;
    struct ContactPosition range;
    struct ContactPosition offset;
    struct ContactPosition velocity;
    struct ContactPosition position;

    range.x = 120;
    range.y = 60;
    range.z = 120;
    position = drawable->position;
    ZeroFill8(&offset);
    ZeroFill8(&velocity);
    offset.x = -140;
    offset.z = -140;
    position.x = (Burst080FC094_Scale(offset.x * gSineTable[(drawable->attribute + 64) & 255])) +
                 (Burst080FC094_Scale(offset.z * gSineTable[drawable->attribute])) + position.x;
    position.z = (Burst080FC094_Scale(-(offset.x * gSineTable[drawable->attribute]))) +
                 (Burst080FC094_Scale(offset.z * gSineTable[(drawable->attribute + 64) & 255])) +
                 position.z;
    SceneParticleBurst_CreateWithPause(&position, &velocity, &range, count, 2, 4);
}

static inline s32 Scale_SpawnSparks(s32 x)
{
    s32 result;
    if (x >= 0)
        result = x >> 12;
    else
        result = -(-x >> 12);
    return result;
}

void Axe_SpawnSparks(struct ChaseActor *actor, struct ContactPosition *origin, s32 angle, s32 frame)
{
    struct {
        u32 zero;
        u32 values[0];
    } buf;
    struct ContactPosition range;
    struct ContactPosition offset;
    struct ContactPosition position;
    struct Axe *context = actor->base.context;
    if (Mod(frame, 2) == 0) {
        s32 z, x2;
        range.x = 60;
        range.y = 60;
        range.z = 40;
        position = *origin;
        MonsterInit_ClearPosition(&buf.zero, &offset);
        switch (context->sparkStep) {
            case 0:
                offset.x = -120;
                offset.z = -120;
                context->sparkStep++;
                break;
            case 1:
                offset.x = -75;
                offset.z = -75;
                context->sparkStep++;
                break;
            case 2:
                offset.x = -30;
                offset.z = -30;
                context->sparkStep++;
                break;
            case 3:
                offset.x = 15;
                offset.z = 15;
                context->sparkStep++;
                break;
            case 4:
                offset.x = 60;
                offset.z = 60;
                context->sparkStep = 0;
                break;
        }
        position.x = (Scale_SpawnSparks(offset.x * gSineTable[(angle + 64) & 255])) +
                     (Scale_SpawnSparks(offset.z * gSineTable[angle & 255])) + position.x;
        x2 = Scale_SpawnSparks(-(offset.x * gSineTable[angle & 255]));
        z = offset.z * gSineTable[(angle + 64) & 255];
        if (z >= 0)
            z >>= 12;
        else
            z = -(-z >> 12);
        position.z = x2 + z + position.z;
        SparkParticle_Spawn(&position, 2, &range, 0, 0, 22, 2, 1);
    }
}

void Camera_RequestShake(u8);

void Axe_UpdateScreenShake(struct ChaseActor *actor)
{
    struct Axe *context = actor->base.context;
    u32 mask = 0x40;
    if (!(actor->base.motionFlags & mask)) {
        if (context->shakeFrames) {
            Camera_RequestShake(context->shakeStrength);
            context->shakeFrames--;
        }
    }
}

static s16 sAxeReverseFlickerPeriods[] = {12, 8, 4, 0};

static s16 sAxeFlickerPeriods[] = {4, 8, 12, 0};

u8 Axe_UpdateFlickerFromLit(u32 *flags, s32 timer, s32 low, s32 high)
{
    u32 index = 2;
    if (timer <= high) {
        index = 0;
        if (timer > low)
            index = 1;
    }
    if (Mod(timer, sAxeReverseFlickerPeriods[index]) == 0) {
        if (*flags & 1)
            *flags &= ~1;
        else
            *flags |= 1;
    }
    if (timer > 60) {
        *flags |= 1;
        return 1;
    }
    return 0;
}

u8 Axe_UpdateFlicker(u32 *flags, s32 timer, s32 low, s32 high)
{
    u32 index = 2;
    if (timer <= high) {
        index = 0;
        if (timer > low)
            index = 1;
    }
    if (Mod(timer, sAxeFlickerPeriods[index]) == 0) {
        if (*flags & 1)
            *flags &= ~1;
        else
            *flags |= 1;
    }
    if (timer > 60) {
        *flags |= 1;
        return 1;
    }
    return 0;
}

void Collider_SetBodyProperties(void *, u16, u32, u32);

void Collider_SetAttackProperties(void *, u32, u32, u32, u32, u32);

void Axe_OnTwinBodyContact(void);

void Axe_OnSecondaryColliderContact(void);

u32 Shadow_Initialize(void *, void *, s32);

static inline u16 Axe_SequenceSelection(struct DisplaySequenceState *source)
{
    return source->sequenceId;
}

void Axe_InitAttackTrail(struct ChaseActor *actor)
{
    struct ContactPackedVector bodySize;
    struct ContactPackedVector bodyOffset;
    struct ContactPackedVector attackSize;
    struct ContactPackedVector attackOffset;
    struct Axe *context = actor->base.context;
    void *sequence;
    s32 i;
    AnimData_Load(&context->twinGraphics, 0x5291);
    Sprite_Init(&context->twinSprite, &context->twinGraphics, 0);
    sequence = ScriptProc_Start(0x922e, 0x3f72);
    {
        struct DisplaySequenceState *drawable =
            &((struct SceneActorControlMotionDrawable *)actor->base.drawable)->sequence;
        Anim_SetSequence(&context->twinSequence, sequence, Axe_SequenceSelection(drawable),
                         context->variant, 0);
    }
    Axe_StepSequence(&context->twinSprite, &context->twinSequence);
    context->twinSprite.flags |= 1;
    context->twinSprite.position = actor->base.body.position;
    context->twinSprite.priority = 1;
    bodySize.x = 24;
    bodySize.y = 70;
    bodySize.z = 24;
    bodyOffset.x = 0;
    bodyOffset.y = 0;
    bodyOffset.z = 0;
    for (i = 0; i < 3; i++) {
        Collider_Init(&context->twinBody[i], 0, 0x5001, 0, 16, &bodySize, &bodyOffset);
        Collider_SetBodyProperties(&context->twinBody[i], 0, 0, 0);
        Collider_SetPosition(&context->twinBody[i], &context->twinOrigin, 0);
        Collider_SetCallback(&context->twinBody[i], Axe_OnTwinBodyContact, context);
        Collider_Refresh(&context->twinBody[i]);
    }

    attackSize.x = 24;
    attackSize.y = 64;
    attackSize.z = 24;
    attackOffset.x = 0;
    attackOffset.y = 0;
    attackOffset.z = 0;
    for (i = 0; i < 3; i++) {
        Collider_Init(&context->twinAttack[i], 0, 0x2401, 0, 16, &attackSize, &attackOffset);
        {
            u16 first = actor->base.attacks.power[0];
            u16 second = actor->base.attacks.knockback[0];
            u32 flags = actor->base.attacks.attributes[0];
            u16 parameter = actor->base.attacks.invincibilityFrames[0];
            Collider_SetAttackProperties(&context->twinAttack[i], first, second, 0, flags, parameter);
        }
        Collider_SetPosition(&context->twinAttack[i], &context->twinOrigin, 0);
        Collider_SetCallback(&context->twinAttack[i], Axe_OnSecondaryColliderContact, context);
    }

    context->twinShadowActive =
        Shadow_Initialize(context->twinShadow, &context->twinSprite.position, 0);
    ActorShadow_Disable(context->twinShadow);
}

void Collider_SetPosition(void *, void *, u32);

s32 Collider_Refresh(void *);

void Axe_UpdateTwinColliders(struct ChaseActor *actor)
{
    struct Axe *axe = actor->base.context;
    s32 i = 0;
    for (; i < 3; i++) {
        struct ContactCollider *attack;
        Collider_SetPosition(&axe->twinBody[i], &axe->twinSprite.position, 0);
        attack = &axe->twinAttack[i];
        Collider_SetPosition(attack, &axe->twinSprite.position, 0);
        Collider_Refresh(attack);
    }
}

void Collider_Remove(void *);

void Shadow_Destroy(u8 *);

void Axe_RemoveTwin(struct ChaseActor *actor)
{
    struct Axe *axe = actor->base.context;
    if (axe->twinSprite.active) {
        s32 i;
        for (i = 0; i < 3; i++)
            Collider_Remove(&axe->twinBody[i]);
        Shadow_Destroy(axe->twinShadow);
        Sprite_Remove(&axe->twinSprite);
    }
}

void Axe_SetTwinPosition(struct ChaseActor *actor, const struct ContactPosition *position)
{
    struct Axe *axe = actor->base.context;
    axe->twinSprite.position = *position;
}

void Axe_SetTwinPalette(struct ChaseActor *actor, void *palette, u32 index)
{
    struct Axe *axe = actor->base.context;
    axe->twinGraphics.paletteKey = index;
    axe->twinGraphics.palette = palette;
}

void Axe_InitTrailColliders(struct ChaseActor *actor)
{
    struct Axe *group = actor->base.context;
    struct ContactPackedVector size, offset;
    s32 i;
    size.x = 24;
    size.y = 64;
    size.z = 24;
    offset.x = 0;
    offset.y = 0;
    offset.z = 0;
    for (i = 0; i < 3; i++) {
        Collider_Init(&group->trailAttack[i], actor->base.body.id, 0x2401, 0, 16, &size,
                      &offset);
        {
            u16 power = actor->base.attacks.power[3];
            u16 knockback = actor->base.attacks.knockback[3];
            u32 attributes = actor->base.attacks.attributes[3];
            u16 invincibilityFrames = actor->base.attacks.invincibilityFrames[3];
            Collider_SetAttackProperties(&group->trailAttack[i], power, knockback, 0, attributes, invincibilityFrames);
        }
        Collider_SetPosition(&group->trailAttack[i], &actor->base.body.position, 0);
        Collider_SetCallback(&group->trailAttack[i], Axe_OnAttackColliderContact, actor);
    }
}

static inline s32 Scale_UpdateTrailColliders(s32 x)
{
    s32 result;
    if (x >= 0)
        result = x >> 12;
    else
        result = -(-x >> 12);
    return result;
}

void Axe_UpdateTrailColliders(struct ChaseActor *actor)
{
    struct Axe *context = actor->base.context;
    struct AxeTrailSlot *entry;
    u32 idx;
    s32 i;
    struct ContactPosition offset;
    struct ContactPosition position;
    if (context->nextTrail == 0)
        idx = 3;
    else
        idx = context->nextTrail - 1;
    entry = &context->trail[idx];
    for (i = 0; i < 3; i++) {
        ZeroFill8(&offset);
        position = context->trailPosition;
        switch (i) {
            case 0:
                offset.x = -120;
                offset.z = -120;
                break;
            case 1:
                offset.x = -30;
                offset.z = -30;
                break;
            case 2:
                offset.x = 60;
                offset.z = 60;
                break;
        }
        position.x = (Scale_UpdateTrailColliders(
                         offset.x * gSineTable[(entry->sprite.attribute + 64) & 255])) +
                     (Scale_UpdateTrailColliders(offset.z * gSineTable[entry->sprite.attribute])) +
                     position.x;
        position.z = Scale_UpdateTrailColliders(-(offset.x * gSineTable[entry->sprite.attribute])) +
                     Scale_UpdateTrailColliders(offset.z *
                                                gSineTable[(entry->sprite.attribute + 64) & 255]) +
                     position.z;
        Collider_SetPosition(&context->trailAttack[i], &position, 0);
        Collider_Refresh(&context->trailAttack[i]);
    }
}

void Axe_RemoveSecondaryColliders(struct ChaseActor *actor)
{
    struct Axe *axe = actor->base.context;
    s32 i;
    for (i = 0; i < 2; i++)
        Collider_Remove(&axe->extraBody[i]);
}

static inline s32 Scale_UpdateBodyColliders(s32 value)
{
    s32 result;
    if (value >= 0)
        result = value >> 12;
    else
        result = -(-value >> 12);
    return result;
}

void Axe_UpdateBodyColliders(struct ChaseActor *actor)
{
    struct Axe *context = actor->base.context;
    struct DisplaySequenceSprite *drawable = actor->base.drawable;
    s32 index = 0;
    struct ContactCollider *attack = &actor->base.colliderB;
    struct {
        u32 zero;
        u32 values[0];
    } buf;
    struct ContactPosition offset;
    struct ContactPosition position;
    s32 i;

    for (index = 0; index < 3; index++) {
        if (WordFlags_Has(AXE_FLAG_HIDDEN, &context->flags) ||
            SceneActorChase_HasPlacementFlags(actor, 0x800)) {
            attack->flags |= CONTACT_COLLIDER_DISABLED;
            ContactCollider_SetFlags(&actor->base.colliderA, 4);
            for (i = 0; i < 2; i++) {
                ContactCollider_SetFlags(&context->extraBody[i], 4);
                ContactCollider_SetFlags(&context->extraAttack[i], 4);
            }
            break;
        }
        ContactCollider_ClearFlags(attack, CONTACT_COLLIDER_DISABLED);
        ContactCollider_ClearFlags(&actor->base.colliderA, CONTACT_COLLIDER_DISABLED);
        for (i = 0; i < 2; i++) {
            ContactCollider_ClearFlags(&context->extraBody[i], CONTACT_COLLIDER_DISABLED);
            ContactCollider_ClearFlags(&context->extraAttack[i], CONTACT_COLLIDER_DISABLED);
        }
        MonsterInit_ClearPosition(&buf.zero, &offset);
        position = actor->base.body.position;
        switch (index) {
            case 0:
                offset.x = -120;
                offset.z = -120;
                break;
            case 1:
                offset.x = -30;
                offset.z = -30;
                break;
            case 2:
                offset.x = 60;
                offset.z = 60;
                break;
        }
        position.x =
            (Scale_UpdateBodyColliders(offset.x * gSineTable[(drawable->attribute + 64) & 255])) +
            (Scale_UpdateBodyColliders(offset.z * gSineTable[drawable->attribute])) + position.x;
        position.z =
            (Scale_UpdateBodyColliders(-(offset.x * gSineTable[drawable->attribute]))) +
            (Scale_UpdateBodyColliders(offset.z * gSineTable[(drawable->attribute + 64) & 255])) +
            position.z;
        if (index == 0) {
            Collider_SetPosition(&actor->base.colliderA, &position, 0);
            Collider_SetPosition(attack, &position, 0);
            Collider_Refresh(attack);
        } else {
            Collider_SetPosition(&context->extraBody[index - 1], &position, 0);
            Collider_SetPosition(&context->extraAttack[index - 1], &position, 0);
            Collider_Refresh(&context->extraAttack[index - 1]);
        }
    }
}

static inline u8 Axe_TestMaskedFlags(u32 value)
{
    if (value)
        return 1;
    return 0;
}

struct AxeAttackSelection {
    u32 *flags;
};

static inline u8 Axe_TestSelectionFlags(u32 mask, const struct AxeAttackSelection *selection)
{
    return WordFlags_Has(mask, selection->flags);
}

#define Axe_ApplyAttack(collider, actor, index)                                                    \
    do {                                                                                           \
        u16 power = (actor)->base.attacks.power[index];                                            \
        u16 force = (actor)->base.attacks.knockback[index];                                           \
        u32 flags = (actor)->base.attacks.attributes[index];                                            \
        u16 duration = (actor)->base.attacks.invincibilityFrames[index];                                     \
        Collider_SetAttackProperties(collider, power, force, 0, flags, duration);                  \
    } while (0)

// confidence=low: fires the axe's attack on the actor collider and both attack colliders, with attack parameters chosen by the context's flags.

void Axe_FireAttack(struct ChaseActor *actor)
{
    struct Axe *context = actor->base.context;
    struct AxeAttackSelection selection;
    u32 reactionFlags;
    u16 duration;

    if (WordFlags_Has(AXE_FLAG_SLAM_ATTACK, &context->flags)) {
        Axe_ApplyAttack(&actor->base.colliderB, actor, 2);
        Axe_ApplyAttack(&context->extraAttack[0], actor, 2);
        Axe_ApplyAttack(&context->extraAttack[1], actor, 2);
    } else {
        u32 value = Flags_MaskedWord(AXE_FLAG_LUNGE_ATTACK, &context->flags);
        selection.flags = &context->flags;
        if (Axe_TestMaskedFlags(value)) {
            s32 power = actor->base.attacks.power[2] * 2;
            s32 force = actor->base.attacks.knockback[2] * 2;
            reactionFlags = actor->base.attacks.attributes[2];
            duration = actor->base.attacks.invincibilityFrames[2];
            Collider_SetAttackProperties(&actor->base.colliderB, power, force, 0, reactionFlags,
                                         duration);
            {
                u32 reactionFlags = actor->base.attacks.attributes[2];
                u16 duration = actor->base.attacks.invincibilityFrames[2];
                Collider_SetAttackProperties(&context->extraAttack[0], power, force, 0,
                                             reactionFlags, duration);
            }
            {
                u32 reactionFlags = actor->base.attacks.attributes[2];
                u16 duration = actor->base.attacks.invincibilityFrames[2];
                Collider_SetAttackProperties(&context->extraAttack[1], power, force, 0,
                                             reactionFlags, duration);
            }
        } else if (Axe_TestSelectionFlags(0x400, &selection)) {
            Axe_ApplyAttack(&actor->base.colliderB, actor, 1);
            Axe_ApplyAttack(&context->extraAttack[0], actor, 1);
            Axe_ApplyAttack(&context->extraAttack[1], actor, 1);
            // concession-ok(duplicate-branches): the ROM still tests flag 0x1000 at 080FCF56 and keeps both copies of the index-0 attack (080FCF66 and 080FCFD4), so the original had a separate 0x1000 arm whose values coincide with the default
        } else if (Axe_TestSelectionFlags(0x1000, &selection)) {
            Axe_ApplyAttack(&actor->base.colliderB, actor, 0);
            Axe_ApplyAttack(&context->extraAttack[0], actor, 0);
            Axe_ApplyAttack(&context->extraAttack[1], actor, 0);
        } else {
            Axe_ApplyAttack(&actor->base.colliderB, actor, 0);
            Axe_ApplyAttack(&context->extraAttack[0], actor, 0);
            Axe_ApplyAttack(&context->extraAttack[1], actor, 0);
        }
    }
}

static inline s32 ReadOption(s32 defaultValue)
{
    s32 value;
    if (Script_GetPc())
        value = Script_GetValue();
    else
        value = defaultValue;
    return value;
}

void Axe_ReadScriptOptions(struct ChaseActor *actor)
{
    struct Axe *axe = actor->base.context;
    if (Script_SeekToKeyword('O')) {
        axe->trailAngleDecay = ReadOption(6);
        axe->returningTrailSpeed = ReadOption(12);
        axe->delay = ReadOption(60);
        axe->turnStep = ReadOption(3);
        axe->relocationDelay = ReadOption(60);
        axe->twinSplitFrames = ReadOption(30);
    }
}

void Axe_UpdateHoverHeight(struct ChaseActor *actor);

void Axe_UpdateRouteWander(struct ChaseActor *actor);

void Axe_UpdateAttackFlash(struct ChaseActor *actor);

s32 Axe_PrepareUpdate(void *p)
{
    Axe_UpdateHoverHeight(p);
    Axe_UpdateRouteWander(p);
    Axe_UpdateAttackFlash(p);
    return 1;
}

void Axe_UpdateScreenShake(struct ChaseActor *actor);

void Axe_TickTrailLifetimes(struct ChaseActor *actor);

struct ChaseActor;

u32 Axe_UpdatePaletteTransition(struct ChaseActor *actor);

void Axe_UpdateBodyColliders(struct ChaseActor *actor);

void Axe_TickCooldowns(struct ChaseActor *actor);

void Axe_FireAttack(struct ChaseActor *actor);

s32 Axe_UpdateEffects(void *actor)
{
    Axe_UpdateScreenShake(actor);
    Axe_TickTrailLifetimes(actor);
    Axe_UpdatePaletteTransition(actor);
    Axe_UpdateBodyColliders(actor);
    Axe_TickCooldowns(actor);
    Axe_FireAttack(actor);
    return 1;
}

void Axe_UpdateFadeOut(struct ChaseActor *actor, s32 frame);

void Axe_RunSpinAttack(struct ChaseActor *actor)
{
    struct Axe *group = actor->base.context;
    u32 flag;
    if (Chase_TakeArrived(actor)) {
        SceneActorChase_SetControl(actor, Axe_UpdateFadeOut, 0x22);
        flag = 0x100;
        flag |= actor->base.motionFlags;
        actor->base.motionFlags = flag;
        Axe_SetTrailPalette(actor, group->blackPalette, AXE_BLACK_TRAIL_PALETTE);
        {
            u32 flag = AXE_FLAG_SPIN_ATTACK;
            group->flags |= flag;
        }
    }
    Axe_EmitMotionTrail(actor);
    if (actor->base.stepDone) {
        SceneActorChase_SetControl(actor, Axe_UpdateVanish, 0x23);
        Chase_SetState(actor, 0, 2, AXE_BEHAVIOR_AFTER_SPIN);
    } else {
        actor->base.stateTimer++;
    }
}

// foundry draft (worker best 92.0%); what differs is mostly register allocation and instruction order

static inline void ResetPhase(struct ChaseActor *actor, u32 state, u32 phase, u32 behavior,
                              u32 counter)
{
    actor->base.state = state;
    actor->base.phase = phase;
    actor->base.behavior = behavior;
    actor->base.stateTimer = counter;
    actor->base.stateEntered = 1;
}

void Axe_EndSpinAttack(struct ChaseActor *actor)
{
    struct Axe *group = actor->base.context;
    u32 mask;
    u16 *motionFlags;
    if (actor->base.stateEntered)
        actor->base.stateEntered = 0;
    if (actor->base.stepDone) {
        motionFlags = &actor->base.motionFlags;
        mask = ~0x100;
        actor->base.motionFlags = mask & *motionFlags;
        {
            u32 *flags = &group->flags;
            u32 mask = ~AXE_FLAG_SPIN_ATTACK;
            *flags &= mask;
        }
        ResetPhase(actor, 0, 0, AXE_ACTION_CIRCLE, 0);
    } else {
        actor->base.stateTimer++;
    }
}

void Axe_TiltRotation(struct ChaseActor *actor, s32 elapsed);

void Axe_RunSlamAttack(struct ChaseActor *actor)
{
    struct Axe *group = actor->base.context;
    u32 flag;
    if (Chase_TakeArrived(actor)) {
        SceneActorChase_SetControl(actor, Axe_TiltRotation, 0x31);
        flag = 0x100;
        flag |= actor->base.motionFlags;
        actor->base.motionFlags = flag;
        {
            u32 flag = AXE_FLAG_SLAM_ATTACK;
            group->flags |= flag;
        }
        Axe_SetTrailPalette(actor, group->blackPalette, AXE_BLACK_TRAIL_PALETTE);
        group->attackCooldowns[0] = group->attackDelays[0];
    }
    if (actor->base.stepDone) {
        SceneActorChase_SetControl(actor, Axe_UpdateVanish, 0x23);
        Chase_SetState(actor, 0, 2, AXE_BEHAVIOR_AFTER_SLAM);
    } else {
        actor->base.stateTimer++;
    }
}

void Axe_EndSlamAttack(struct ChaseActor *actor)
{
    if (actor->base.stateEntered)
        actor->base.stateEntered = 0;
    if (actor->base.stepDone) {
        u32 mask = 0x100;
        actor->base.motionFlags &= ~mask;
        Chase_SetState(actor, 0, 0, AXE_ACTION_CIRCLE);
    } else
        actor->base.stateTimer++;
}

void Axe_UpdateTargetWindup(struct ChaseActor *actor, s32 elapsed);

static inline void Or16(u32 m, u16 *p)
{
    *p = m | *p;
}

static inline void Restart(struct ChaseActor *actor)
{
    SceneActorChase_SetControl(actor, Axe_UpdateVanish, 0x23);
    Chase_SetState(actor, 0, 2, AXE_BEHAVIOR_AFTER_LUNGE);
}

void Axe_RunLungeAttack(struct ChaseActor *actor)
{
    struct Axe *context = actor->base.context;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        SceneActorChase_SetControl(actor, Axe_UpdateTargetWindup, 0x35);
        Or16(0x100, &actor->base.motionFlags);
        WordFlags_Set(AXE_FLAG_LUNGE_ATTACK, &context->flags);
        context->attackCooldowns[1] = context->attackDelays[1];
        Or16(0x1000, &actor->base.placementFlags);
    }
    if (actor->base.stepDone) {
        Restart(actor);
    } else {
        ++actor->base.stateTimer;
    }
}

void Axe_EndLungeAttack(struct ChaseActor *actor)
{
    if (actor->base.stateEntered)
        actor->base.stateEntered = 0;
    if (actor->base.stepDone) {
        u32 mask = 0x100;
        actor->base.motionFlags &= ~mask;
        Chase_SetState(actor, 0, 0, AXE_ACTION_CIRCLE);
    } else
        actor->base.stateTimer++;
}

void Axe_UpdateTrailFadeIn(struct ChaseActor *actor, s32 frame);

void Axe_RunThrowAttack(struct ChaseActor *actor)
{
    struct Axe *group = actor->base.context;
    u32 flag;
    if (Chase_TakeArrived(actor)) {
        SceneActorChase_SetControl(actor, Axe_UpdateTrailFadeIn, 0x27);
        flag = 0x100;
        flag |= actor->base.motionFlags;
        actor->base.motionFlags = flag;
        {
            u32 flag = AXE_FLAG_THROW_ATTACK;
            group->flags |= flag;
        }
        group->attackCooldowns[2] = group->attackDelays[2];
        Axe_SetTrailPalette(actor, group->redPalette, AXE_RED_TRAIL_PALETTE);
        group->flashStartRequest = 1;
        Sound_PlaySong(0x16F);
    }
    if (actor->base.stepDone) {
        SceneActorChase_SetControl(actor, Axe_UpdateVanish, 0x23);
        Chase_SetState(actor, 0, 2, AXE_BEHAVIOR_AFTER_THROW);
    } else {
        actor->base.stateTimer++;
    }
}

static inline u16 Mask16(u16 *p, u32 m)
{
    return *p & m;
}

void Axe_EndThrowAttack(struct ChaseActor *actor)
{
    struct Axe *context = actor->base.context;
    u32 *flags;
    u32 mask;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered))
        context->flashStopRequest = 1;
    if (actor->base.stepDone) {
        Axe_SetTrailPalette(actor, context->blackPalette, AXE_BLACK_TRAIL_PALETTE);
        actor->base.motionFlags = Mask16(&actor->base.motionFlags, ~0x100);
        flags = &context->flags;
        mask = ~AXE_FLAG_THROW_ATTACK;
        *flags &= mask;
        Chase_SetBehavior(actor, AXE_ACTION_CIRCLE);
    } else {
        ++actor->base.stateTimer;
    }
}

void Axe_UpdateTwinSplit(void);

void Axe_RunTwinAttack(struct ChaseActor *actor)
{
    struct Axe *context = actor->base.context;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        SceneActorChase_SetControl(actor, Axe_UpdateTwinSplit, 0x2A);
        Or16(0x100, &actor->base.motionFlags);
        context->attackCooldowns[3] = context->attackDelays[3];
    }
    if (actor->base.stepDone) {
        actor->base.motionFlags = Mask16(&actor->base.motionFlags, ~0x100);
        SceneActorChase_SetControl(actor, Axe_UpdateVanish, 0x23);
        Chase_SetBehavior(actor, AXE_ACTION_RELOCATE);
    } else {
        ++actor->base.stateTimer;
    }
}

struct AxePlayer {
    u8 pad[0x30];
    struct ContactPosition position;
};

static inline u32 RandomFirst(u32 bits)
{
    u32 index, value;
    gRandomIndex = (gRandomIndex + 1) & 1023;
    index = gRandomIndex * 2;
    value = *(const u16 *)(index + RANDOM_TABLE_ADDR);
    return value & bits;
}

static inline u16 Random_FollowDeceleratingRoute(void)
{
    gRandomIndex = (gRandomIndex + 1) & 1023;
    return *(const u16 *)(gRandomIndex * 2 + (u32)gRandomTable);
}

static inline u32 Facing(u32 value, u8 *direction)
{
    return (value & 63) + *direction;
}

// confidence=low: follows nine stored route points and retargets around the player; action role tentative.

void Axe_FollowDeceleratingRoute(struct ChaseActor *actor)
{
    struct Axe *route = actor->base.context;
    struct ContactPosition delta, target;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        u32 origin, savedOrigin;
        u32 angle;
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        route->routePointIndex = 0;
        target = (*(struct AxePlayer **)gPlayers)->position;
        origin = (u32)gRandomTable + (PARTICLE_RANDOM_SAMPLE_ORIGIN - RANDOM_TABLE_ADDR);
        angle = RandomFirst(255);
        SceneRoute_ProjectRandomOffset(&delta, angle, 512, origin, &savedOrigin);
        target.x += delta.x;
        target.z += delta.z;
        Chase_Delta(&delta, &actor->base.body.position, &target);
        Polar(&route->driftMotion,
              Facing(ParticleRandom_ReadRelativeSample(savedOrigin, (const u16 *)RANDOM_TABLE_ADDR),
                     &actor->base.tracking.heading) &
                  255,
              32);
        route->routeSpeed = 1;
    }
    Chase_Delta(&delta, &actor->base.body.position, &route->routePoints[route->routePointIndex]);
    Axe_EmitMotionTrail(actor);
    if (delta.x * delta.x + delta.z * delta.z > 1024) {
        actor->base.body.direction =
            Math_Atan2(route->routePoints[route->routePointIndex].x - actor->base.body.position.x,
                       route->routePoints[route->routePointIndex].z - actor->base.body.position.z);
        Polar(&delta, actor->base.body.direction, route->routeSpeed);
        actor->base.body.motion.x += delta.x;
        actor->base.body.motion.z += delta.z;
        route->driftMotion = actor->base.body.motion;
    } else if (++route->routePointIndex > 8) {
        Chase_Delta(&route->driftMotion, &actor->base.body.position, &route->routePoints[8]);
        route->driftMotion.y = 0;
        actor->base.body.position.x = route->routePoints[8].x;
        actor->base.body.position.z = route->routePoints[8].z;
        route->routePointIndex = 0;
        target = (*(struct AxePlayer **)gPlayers)->position;
        Polar(&delta, Facing(Random_FollowDeceleratingRoute(), &actor->base.tracking.heading) & 255,
              512);
        target.x += delta.x;
        target.z += delta.z;
        Chase_Delta(&delta, &actor->base.body.position, &target);
        route->routeSpeed >>= 1;
        return;
    }
    if (Mod(actor->base.stateTimer, 16) == 0 && route->routeSpeed <= 11)
        ++route->routeSpeed;
    ++actor->base.stateTimer;
}

static inline u16 Random_FollowAcceleratingRoute(void)
{
    gRandomIndex = (gRandomIndex + 1) & 1023;
    return *(const u16 *)(gRandomIndex * 2 + (u32)gRandomTable);
}

// confidence=low: follows nine stored route points and retargets around the player; action role tentative.

void Axe_FollowAcceleratingRoute(struct ChaseActor *actor)
{
    struct Axe *route = actor->base.context;
    struct ContactPosition delta, target;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        u32 origin, savedOrigin;
        u32 angle;
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        route->routePointIndex = 0;
        target = (*(struct AxePlayer **)gPlayers)->position;
        origin = (u32)gRandomTable + (PARTICLE_RANDOM_SAMPLE_ORIGIN - RANDOM_TABLE_ADDR);
        angle = RandomFirst(255);
        SceneRoute_ProjectRandomOffset(&delta, angle, 512, origin, &savedOrigin);
        target.x += delta.x;
        target.z += delta.z;
        Chase_Delta(&delta, &actor->base.body.position, &target);
        Polar(&route->driftMotion,
              Facing(ParticleRandom_ReadRelativeSample(savedOrigin, (const u16 *)RANDOM_TABLE_ADDR),
                     &actor->base.tracking.heading) &
                  255,
              32);
        route->routeSpeed = 1;
    }
    Chase_Delta(&delta, &actor->base.body.position, &route->routePoints[route->routePointIndex]);
    Axe_EmitMotionTrail(actor);
    if (delta.x * delta.x + delta.z * delta.z > 1024) {
        actor->base.body.direction =
            Math_Atan2(route->routePoints[route->routePointIndex].x - actor->base.body.position.x,
                       route->routePoints[route->routePointIndex].z - actor->base.body.position.z);
        Polar(&delta, actor->base.body.direction, route->routeSpeed);
        actor->base.body.motion.x += delta.x;
        actor->base.body.motion.z += delta.z;
        route->driftMotion = actor->base.body.motion;
    } else if (++route->routePointIndex > 8) {
        Chase_Delta(&route->driftMotion, &actor->base.body.position, &route->routePoints[8]);
        route->driftMotion.y = 0;
        actor->base.body.position.x = route->routePoints[8].x;
        actor->base.body.position.z = route->routePoints[8].z;
        route->routePointIndex = 0;
        target = (*(struct AxePlayer **)gPlayers)->position;
        Polar(&delta, Facing(Random_FollowAcceleratingRoute(), &actor->base.tracking.heading) & 255,
              256);
        target.x += delta.x;
        target.z += delta.z;
        Chase_Delta(&delta, &actor->base.body.position, &target);
        return;
    }
    if (Mod(actor->base.stateTimer, 16) == 0 && route->routeSpeed <= 17)
        ++route->routeSpeed;
    ++actor->base.stateTimer;
}

static void *sAxeBehaviorHandlers[] = {
    Axe_RunSpinAttack,
    Axe_EndSpinAttack,
    Axe_RunSlamAttack,
    Axe_EndSlamAttack,
    Axe_RunLungeAttack,
    Axe_EndLungeAttack,
    Axe_RunThrowAttack,
    Axe_EndThrowAttack,
    Axe_RunTwinAttack,
    Axe_FollowDeceleratingRoute,
    Axe_FollowAcceleratingRoute,
};

void Axe_InitActionCallbacks(struct ChaseActor *actor)
{
    actor->base.behaviorCallbacks = sAxeBehaviorHandlers;
}

void Axe_UpdateWaitingAnimation(struct RoomActor *actor, s32 frame);

static inline u16 SetFlag(struct ChaseActor *actor, u32 mask)
{
    u16 *flags = &actor->base.motionFlags;
    return *flags = mask | *flags;
}

void Axe_UpdatePlayerDestinationPhase(struct ChaseActor *actor)
{
    struct SceneActorRegistryControlGroup *group = &actor->group.common;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        SceneActorChase_SetControl(actor, Axe_UpdateWaitingAnimation, 10);
        SetFlag(actor, 0x100);
        group->gate.counter = group->gate.duration;
    }
    if (actor->base.stepDone)
        Axe_BeginMoveToPosition(actor, ((u8 **)gPlayers)[0] + 0x30);
    else
        actor->base.stateTimer++;
}

// confidence=low: after the wait, selects a route point and starts the stored movement spline.

static inline u32 CellIndex_UpdateRouteDestinationPhase(s32 x, s32 z)
{
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        return 0;
    return gTerrainMap->rows[z] + x;
}

static inline void SetState_UpdateRouteDestinationPhase(struct ChaseActor *actor, u8 state,
                                                        u8 phase, u8 behavior, u32 counter)
{
    actor->base.state = state;
    actor->base.phase = phase;
    actor->base.behavior = behavior;
    actor->base.stateTimer = counter;
    actor->base.stateEntered = 1;
}

void Axe_UpdateRouteDestinationPhase(struct ChaseActor *actor)
{
    struct Axe *context = actor->base.context;
    struct AxeVec targetStorage;
    struct AxeVec *target;
    struct AxeVec *copy;
    struct SceneActorChaseRoutePoint *point;
    if (actor->base.stateEntered)
        actor->base.stateEntered = 0;
    if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque))
        return;
    if (((s32)actor->base.stateTimer) > 60) {
        Axe_SelectRandomRoutePoint(actor);
        target = &targetStorage;
        point = (&actor->group.homeRoute)->point;
        target->x = point->x;
        target->z = point->z;
        {
            s32 cellX = target->x >> 8, cellZ = target->z >> 8;
            copy = target;
            target->y = CellHeight(target, CellIndex_UpdateRouteDestinationPhase(cellX, cellZ));
        }
        Axe_SetMovementEndpoints(actor, copy);
        Axe_StepCurveMotion(actor);
        SetState_UpdateRouteDestinationPhase(actor, 0, 0, 1, 0);
        {
            struct AxeVec *position = (struct AxeVec *)(&actor->base.body.position);
            target = &targetStorage;
            target->x -= position->x;
            copy->y -= position->y;
            copy->z -= position->z;
        }
        actor->base.nextDirection = Math_Atan2(target->x, copy->z);
        ZeroFill8(&context->driftMotion);
    } else
        actor->base.stateTimer++;
}

static void *sAxeAltBehaviorHandlers[] = {
    Axe_UpdatePlayerDestinationPhase,
    Axe_UpdateRouteDestinationPhase,
};

void Axe_InitEventCallbacks(struct ChaseActor *p)
{
    p->base.alertCallbacks = sAxeAltBehaviorHandlers;
}

s32 Axe_AdvanceReactionCount(struct ChaseActor *actor)
{
    struct Axe *context = actor->base.context;
    u16 *flags;
    u32 mask;
    if (actor->base.reactionSoundVariant == 0)
        Sound_PlaySong(0x211);
    else
        Sound_PlaySong(0x13E);
    flags = &actor->base.motionFlags;
    mask = ~0x20;
    *flags = mask & *flags;
    if (*flags & 0x8000)
        context->reactionHoldTimer = 8;
    if (context->reactionCount <= 2)
        ++context->reactionCount;
    if (!SceneActorTurn_Flags(flags, 0x8100)) {
        if (!WordFlags_Has(AXE_FLAG_VANISHING, &context->flags) && context->reactionCount > 2) {
            Chase_SetState(actor, 0, 2, AXE_BEHAVIOR_THROW);
            context->reactionCount = 0;
            return 1;
        }
    }
    return 1;
}

s32 Axe_PrepareUpdate(void *p);

s32 Axe_UpdateEffects(void *s);

s32 Callback_InvokeActor(void *, void *);

void SceneActorControl_DispatchControl(void *);

s32 Axe_OnUpdate(struct ChaseActor *actor)
{
    Axe_PrepareUpdate(actor);
    Callback_InvokeActor(actor, actor->base.stateCallbacks[actor->base.state]);
    SceneActorControl_DispatchControl(actor);
    Axe_UpdateEffects(actor);
    return 1;
}

void SceneActor_UpdateBehaviorCallbacks(struct ChaseActor *);

s32 Axe_OnRender(struct ChaseActor *actor)
{
    SceneActorChase_TrackPlayer(actor);
    SceneActor_UpdateBehaviorCallbacks(actor);
    return 0;
}

void Axe_RemoveSecondaryColliders(struct ChaseActor *actor);

void Axe_RemoveTrailSprites(struct ChaseActor *actor);

void SceneActorEffects_ReleaseResources(void *);

s32 Axe_ReleaseResources(void *p)
{
    Axe_RemoveSecondaryColliders(p);
    Axe_RemoveTrailSprites(p);
    Axe_RemoveTwin(p);
    SceneActorEffects_ReleaseResources(p);
    return 0;
}

void Axe_InitProfile(struct ChaseActor *actor);

void Axe_InitAttackCooldowns(struct ChaseActor *actor);

void Axe_ReadScriptOptions(struct ChaseActor *actor);

void Axe_InitEffectPalettes(struct ChaseActor *actor);

void Axe_InitColliders(struct ChaseActor *actor);

s32 Axe_OnUpdate(struct ChaseActor *p);

s32 Axe_GetActorCategory(void);

void Axe_UpdateTurnAnimation(struct RoomActor *actor, u32 events);

void Axe_OnAnimationReset(struct ChaseActor *actor);

void Axe_BeginProfileEntry(struct ChaseActor *actor);

void Axe_ConvergeRecoveryMotion(struct ChaseActor *actor);

void Axe_UpdateDefeat(struct ChaseActor *actor, s32 frame);

s32 Axe_CanAdvanceHover(struct ChaseActor *actor);

void SceneActorTarget_ResolvePendingObject(void);

s32 Axe_AdvanceReactionCount(struct ChaseActor *actor);

void Axe_InitHoverState(struct ChaseActor *actor);

void Axe_OnReaction(void);

void Axe_ReleaseAndIdle(struct ChaseActor *actor);

void Axe_UpdateDamageSpin(struct ChaseActor *actor, s32 frame);

void SceneActorBehavior_InitializeShadow(void *);

void Axe_InitMotionTable(struct ChaseActor *actor);

void Axe_InitActionCallbacks(struct ChaseActor *actor);

void Axe_InitEventCallbacks(struct ChaseActor *p);

void Axe_InitTrailSprites(struct ChaseActor *owner);

void Axe_InitRoutePointHistory(struct ChaseActor *actor);

void Axe_InitTrailColliders(struct ChaseActor *actor);

s32 Axe_OnRender(struct ChaseActor *actor);

s32 Axe_ReleaseResources(void *p);

void Memory_Clear(void *dst, s32 bytes); /* zero fill (bytes, then CpuSet words) */

void SceneActorReaction_OnEnemyDefault(void);

u8 SceneActorTarget_UpdateTrackedContact(void *);

void SceneActorReaction_SinkAndRemove(void);

void SceneActorReaction_ResolvePlacementDamage(void);

void SceneActorPlacement_ResetStateThree(void);

void SceneActorReaction_BeginTargetRecovery(void);

void SceneActorScript_OnCommand(void *actor, const u16 *command);

void SceneActorMovement_ResolveRoutePosition(void *);

void SceneActorPlacement_HideActor(void *, s32);

void SceneActorAnimation_SelectDirectionalEntry(struct RoomActor *, s32);

void SceneActorBehavior_InstallCallbackTables(void *);

void SceneActorTerrain_ReadScriptParameters(void *);

void *Heap_Alloc(s32 size); /* first-fit allocation from gHeapHead; NULL on failure */

void SceneActorRegistry_SetObjectContext(void *, void *, s32, s32);

extern SceneActorCommandHandler gMonsterBaseScriptCommands[];

s32 Anim_Step(void *, void *);

u8 SceneActorRegistry_LinkActor(void *);

static inline void AxeInit_InstallPrimary(struct ChaseActor *actor, void *update, s32 (*animationQuery)(void),
                                          void *onEntry, void *onAlternateEntry, void *onStanding, void *hidden, void *onReaction,
                                          void *onDefeat, void *defaultReaction, s32 (*contactResult)(void *),
                                          void *targetQuery, void *damage, void *contact)
{
    MonsterInit_SetBehaviorFlags(actor, 0x2000);
    actor->base.onUpdate = update;
    MonsterInit_WriteValueQuery(&actor->base.animationQuery.value, animationQuery);
    actor->base.onEntry = onEntry;
    actor->base.onAlternateEntry = onAlternateEntry;
    actor->base.onStanding = onStanding;
    actor->base.onReaction = onReaction;
    actor->base.onDefeat = onDefeat;
    actor->base.onHidden = hidden;
    actor->base.defaultReaction = defaultReaction;
    MonsterInit_WriteResultCallback(&actor->base.contactQuery.result, contactResult);
    MonsterInit_WriteDataPointer(&actor->base.commandTable.opaque, gMonsterBaseScriptCommands);
    actor->base.routeReset = 0;
    actor->base.targetQuery = targetQuery;
    actor->base.sinkCallback = SceneActorReaction_SinkAndRemove;
    actor->base.onDamage = damage;
    actor->base.onContact = contact;
    actor->base.onLanding = 0;
    MonsterInit_ClearMotion(actor);
}

static inline void AxeInit_InstallCompletionCallbacks(struct ChaseActor *actor)
{
    actor->base.onMessage = SceneActorScript_OnCommand;
    actor->base.update = (SceneActorResultCallback)Axe_OnRender;
    actor->base.destroy = (SceneActorResultCallback)Axe_ReleaseResources;
}

static inline void AxeInit_InstallRoutes(struct ChaseActor *actor)
{
    actor->base.routeReset = Axe_InitHoverState;
    actor->base.reactionGate = Axe_OnReaction;
}

static inline u8 AxeInit_BoundedVariant(s32 variant)
{
    if (variant > 1)
        return 1;
    return variant;
}

static inline void AxeInit_SetVariant(struct ChaseActor *actor, u8 variant)
{
    ((struct Axe *)actor)->variant = variant;
}

static inline void AxeInit_InitializePaletteRange(struct ChaseActor *actor, u32 alternate,
                                                  u32 current)
{
    actor->base.alternatePalette = MonsterInit_GetPaletteBase(actor) + alternate;
    actor->base.paletteBank = MonsterInit_GetPaletteBase(actor) + current;
}

s32 Axe_Init(void *object)
{
    struct Axe *axe = object;
    struct ChaseActor *actor = &axe->chase;
    struct SceneActorChaseGroup *group = &axe->chase.group;
    // concession-ok(const-local): The CpuSet position clears use the same fixed source word.
    u32 zero;
    struct ContactPosition widgetOrigin;
    u32 flag;
    s32 variant;

    axe->flags = 0;
    SceneActorRegistry_SetObjectContext(actor, actor, 0, 1);
    ((struct Axe *)actor)->variant = Script_GetKeywordValue('t', 0);
    variant = AxeInit_BoundedVariant(((struct Axe *)actor)->variant);
    AxeInit_SetVariant(&axe->chase, variant);
    if (variant == 0)
        MonsterInit_SetCategory(actor, MONSTER_CATEGORY_AXE);
    else
        MonsterInit_SetCategory(actor, MONSTER_CATEGORY_AXE_VARIANT);
    Axe_InitProfile(actor);
    if (actor->base.drawableKind == 0) {
        u8 *heap;
        actor->base.drawable = Heap_Alloc(0x5C);
        Memory_Clear(actor->base.drawable, 0x5C);
        heap = MonsterInit_Drawable(actor);
        MonsterInit_InitializeSprite(heap, 0x5291, 0x3F72);
        if (actor->base.category == 0x11 || actor->base.category == 0x17)
            heap[7] = 1;
        actor->base.body.direction = 0;
    } else {
        u8 *heap;
        actor->base.drawable = Heap_Alloc(0x80);
        Memory_Clear(actor->base.drawable, 0x80);
        heap = MonsterInit_Drawable(actor);
        MonsterInit_ClearPosition(&zero, &widgetOrigin);
        MonsterInit_InitializeWidget(heap, 0xCB05, 0x5291, &widgetOrigin);
        actor->base.animationIndex = 0xFF;
    }
    MonsterInit_InitializePursuitBody(&axe->chase, &zero);
    axe->halfHealth = MonsterInit_GetHealth(actor) >> 1;
    Axe_InitAttackCooldowns(actor);
    if (Script_SeekToKeyword('p')) {
        u32 height;
        actor->base.body.position.x = MonsterInit_ReadHalfword(0);
        actor->base.body.position.y = MonsterInit_ReadHalfword(0);
        actor->base.body.position.z = MonsterInit_ReadHalfword(0);
        actor->base.terrainCell = MonsterInit_CellIndex(&actor->base.body.position);
        height = MonsterInit_TerrainHeight(MonsterInit_GetTerrainCell(actor),
                                           &actor->base.body.position);
        actor->base.groundHeight = height;
        axe->groundHeight = height;
    } else {
        axe->groundHeight = actor->base.groundHeight;
    }
    axe->routeId = Script_GetKeywordValue('w', -1);
    Axe_ReadScriptOptions(actor);
    axe->target.collision = gPlayers[0]->body.position;
    MonsterInit_ReadPalette(actor, 0x2BD, 0x192);
    AxeInit_InitializePaletteRange(actor, 0, 2);
    Axe_InitEffectPalettes(actor);
    MonsterInit_SetAlternatePaletteOffset(actor, 0x1EE);
    Axe_InitColliders(actor);
    AxeInit_InstallPrimary(
        actor, Axe_OnUpdate, Axe_GetActorCategory, Axe_UpdateTurnAnimation, Axe_OnAnimationReset,
        Axe_BeginProfileEntry, 0, Axe_ConvergeRecoveryMotion, Axe_UpdateDefeat,
        SceneActorReaction_OnEnemyDefault, Axe_CanAdvanceHover,
        SceneActorTarget_ResolvePendingObject, SceneActorReaction_ResolvePlacementDamage,
        Axe_AdvanceReactionCount);
    MonsterInit_InitializeGroup(group, &axe->routeProbe, &axe->destination, 0, 0, 0, 0, 1);
    AxeInit_InstallRoutes(actor);
    group->responseCallback = 0;
    group->routeRestoreCallback = 0;
    group->releaseControl = Axe_ReleaseAndIdle;
    group->heldControl = Axe_UpdateDamageSpin;
    MonsterInit_SetMotionFlags(actor, 0x60);
    MonsterInit_SetBehaviorFlags(actor, 0x200);
    MonsterInit_SetStatusFlags(actor, 0x02100408);
    SceneActorBehavior_InitializeShadow(actor);
    SceneActorTerrain_ReadScriptParameters(actor);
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
    if (Script_GetKeywordValue('S', 0) != 0 || !MonsterInit_IsInCurrentRegion(actor))
        SceneActorPlacement_HideActor(actor, 0);
    SceneActorAnimation_SelectDirectionalEntry(actor, 0);
    if (actor->base.drawableKind == 0)
        DisplaySequence_Step(actor->base.drawable);
    else
        Anim_Step(actor->base.drawable + 0x20, actor->base.drawable);
    MonsterInit_ClearReceiver(actor);
    SceneActorBehavior_InstallCallbackTables(actor);
    Axe_InitMotionTable(actor);
    Axe_InitActionCallbacks(actor);
    Axe_InitEventCallbacks(actor);
    MonsterInit_Drawable(actor)[7] = 1;
    actor->base.bounceTenths = 0;
    Axe_InitTrailSprites(actor);
    Axe_InitRoutePointHistory(actor);
    Axe_InitTrailColliders(actor);
    MonsterInit_SaveControl(MonsterInit_SavedControlOf(actor), actor);
    actor->base.saved.privateFlags = axe->flags;
    AxeInit_InstallCompletionCallbacks(actor);
    if (!SceneActorRegistry_LinkActor(actor))
        return -1;
    return 0;
}

s32 Axe_Init(void *object);

void Heap_Free(void *);

void Axe_Create(void)
{
    struct Axe *axe = Heap_Alloc(sizeof(*axe));
    if (axe != NULL) {
        Memory_Clear(axe, sizeof(*axe));
        if (Axe_Init(axe) < 0) {
            Axe_ReleaseResources(axe);
            Heap_Free(axe);
        }
    }
}
