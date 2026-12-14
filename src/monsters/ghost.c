#include "effects/orbits/particle_spawn.h"
#include "effects/particles/spark_particle_spawn.h"
#include "engine/math/random.h"
#include "monsters/ghost.h"
#include "engine/math/math_shift.h"
#include "scene/collision/scene_actor_stimulus.h"
#include "system/game_state/game_state_flags.h"
#include "scene/actor/scene_actor_reaction.h"
#include "scene/motion/scene_actor_turn.h"
#include "engine/word_flags.h"

#include "global.h"

#include "scene/actor/scene_actor_reset.h"

#include "player/player.h"

#include "scene/actor/scene_actor_state.h"

#include "scene/motion/scene_actor_chase_reaction.h"

#include "scene/motion/scene_actor_terrain.h"

#include "npc/manager/scene_actor_animation.h"

#include "engine/engine.h"

#include "engine/ram.h"

#include "scene/actor/scene_actor_control_phase.h"

#include "scene/motion/scene_actor_chase_shared.h"

#include "script/script_utility.h"

#include "scene/motion/scene_actor_route.h"

#include "scene/actor/scene_actor_visibility.h"

#include "scene/actor/scene_actor_control_helpers.h"

#include "engine/engine_globals.h"

#include "scene/collision/contact_actor.h"

#include "engine/math/movement_curve.h"

#include "scene/actor/scene_actor_control_motion.h"

#include "engine/video/display_sequence_inline.h"

#include "ui/title/actor_animation_controller.h"

#include "debug.h"

#include "scene/actor/scene_actor_behavior.h"

#include "engine/input.h"

#include "gba/io_reg.h"

#include "scene/collision/scene_body_api.h"

#include "engine/video/render.h"

#include "system/game_state/game_state.h"

#include "monsters/scene_actor_init_group.h"

#include "monsters/scene_actor_init_graphics.h"
#include "scene/collision/scene_actor_contact_response.h"
#include "bosses/vanargand/vanargand_projectiles.h"
#include "scene/motion/scene_actor_displacement.h"
#include "scene/motion/scene_actor_stagger.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/motion/scene_actor_chase.h"
#include "objects/hazards/falling_objects.h"
#include "bosses/vanargand/vanargand_parts.h"

/* The Ghost context flag word. */
static inline u8 Ghost_TestFlags(struct Ghost *a, u32 mask)
{
    if (a->flags & mask)
        return 1;
    return 0;
}

static inline void Ghost_SetFlags(struct Ghost *a, u32 mask)
{
    a->flags |= mask;
}

static inline void Ghost_ClearFlags(struct Ghost *context, u32 bits)
{
    u32 mask = ~bits;
    context->flags &= mask;
}

/* Empty callback; callers have not been identified. */

void Ghost_NoOp(void)
{
}

static inline void Ghost_AdjustPlayerSlowdown(struct Player *player, s32 adjustment)
{
    player->movementSpeedReduction += adjustment;
}

// confidence=low: contact type 1 interrupts control and starts a linked-player reaction.

void Ghost_GrabPlayerOnContact(void *unused, struct ContactCollider *contact,
                                struct ChaseActor *actor)
{
    if (!SceneActor_ActionsBlocked(actor) &&
        !SceneActorChase_QueryMotionFlagComponent(actor, 0x4000) && contact->contactFlags == 1) {
        struct Ghost *context = actor->base.context;
        u8 linked;
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0x10);
        SceneActorChase_SetState(actor, SCENE_ACTOR_STATE_ACTIVE, 2, GHOST_BEHAVIOR_DRAIN);
        EffectCollision_Disable(&actor->base.colliderB);
        EffectCollision_Disable(&actor->base.colliderA);
        SceneActorChase_ClearBits(&actor->base.reactionFlags, 0x180);
        /* The linked flag is read here, but the result goes unused. */
        linked = Ghost_TestFlags(context, GHOST_FLAG_SLOWING_PLAYER);
        Ghost_AdjustPlayerSlowdown(gPlayers[0], GHOST_SLOWDOWN);
        Ghost_SetFlags(context, GHOST_FLAG_SLOWING_PLAYER);
        context->touchRevealFrames = 3;
        Sound_PlaySong(0x3CB);
    }
}

/* Ghost_OnBodyContact: forwards the contact unless the actor is unavailable or flagged */

void SceneActorBehavior_ApplyContactReaction(void *, void *, struct ChaseActor *);

void Ghost_OnBodyContact(struct ContactCollider *source, void *destination,
                                         struct ChaseActor *actor)
{
    if (SceneActor_ActionsBlocked(actor))
        return;
    if (SceneActorChase_QueryMotionFlagComponent(actor, 0x4000))
        return;
    if (SceneActor_MaskedHalfword(0x800, &source->flags))
        return;
    SceneActorBehavior_ApplyContactReaction(source, destination, actor);
}

extern s16 gSineTable[];

s32 Div(s32, s32);

void CpuSet(const void *, void *, u32);

void Bee_BuildMovementCurve(void *, void *);

void Bee_SubVector(void *, void *, void *);

s32 Bee_GetMovementVariant(void *);

s32 Mod(s32, s32);

void Player_SubtractEnergy(void *, u32);

void Player_StartStatusTimer(void *, u32, u32);

static inline void Ghost_SelectDirectionalAnimation(struct RoomActor *actor, u32 selection,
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

static inline s32 Ghost_UnwrapProgressCounter(s32 n)
{
    return n - 256;
}

// confidence=low: drains player energy while tracking the player's wrapping progress counter.

void Ghost_UpdateDrainControl(struct RoomActor *actor)
{
    struct Ghost *body = actor->context;
    struct SceneActorProfileEntry *entry =
        SceneActorProfiles_GetEntryAddress(actor->profileId, actor->profileMode, GHOST_ANIM_FLY);
    u32 variant, flags;
    s32 delta;
    if (SceneActorControl_TakeFlag(&actor->controlEntered)) {
        body->drainStart = gPlayers[0]->facingChangeEffects;
        body->drainCounter = 0;
        ((struct ChaseActor *)actor)->base.animationDurationScale = 16;
    }
    Ghost_GetDirectionalFrame(actor->body.direction, &variant, &flags);
    Ghost_SelectDirectionalAnimation(actor, entry->value, variant, flags);
    if (((struct ChaseActor *)actor)->base.paletteOffset == 0) {
        if (Mod(((struct ChaseActor *)actor)->base.frameCounter, body->drainInterval) == 0)
            Player_SubtractEnergy(gPlayers[0], ((struct ChaseActor *)actor)->base.attacks.power[0]);
    } else if (((struct ChaseActor *)actor)->base.paletteOffset == 1) {
        if (Mod(((struct ChaseActor *)actor)->base.frameCounter, body->drainInterval) == 0)
            Player_SubtractEnergy(gPlayers[0], ((struct ChaseActor *)actor)->base.attacks.power[0]);
        if (gPlayers[0])
            Player_StartStatusTimer(gPlayers[0], 1, 900);
    }
    {
        s32 start = body->drainStart, now = gPlayers[0]->facingChangeEffects;
        if (now < start) {
            delta = now - Ghost_UnwrapProgressCounter(start);
        } else
            delta = now - start;
    }
    if (body->drainElapsed != delta) {
        if (Mod(body->drainElapsed, 4) == 0)
            SceneActorChase_SetReactionFlags(actor, 32);
        body->drainElapsed = delta;
    }
    if (body->drainElapsed > body->drainDuration)
        actor->stepDone = 1;
}

void Ghost_UpdateDirectionalPose(struct RoomActor *actor)
{
    struct SceneActorProfileEntry *entry;
    u32 variant, flags;
    SceneActorControl_TakeFlag(&actor->controlEntered);
    entry = SceneActorProfiles_GetEntryAddress(actor->profileId, actor->profileMode, GHOST_ANIM_FLY);
    Ghost_GetDirectionalFrame(actor->body.direction, &variant, &flags);
    Ghost_SelectDirectionalAnimation(actor, entry->value, variant, flags);
}

void Ghost_UpdateMovingPose(struct RoomActor *actor)
{
    struct SceneActorProfileEntry *entry;
    u32 variant, flags;
    if (SceneActorControl_TakeFlag(&actor->controlEntered))
        actor->animationDurationScale = 0x40;
    SceneActorAnimation_SelectDirectionalEntry(actor, GHOST_ANIM_FLY);
    Ghost_GetDirectionalFrame(actor->body.direction, &variant, &flags);
    entry = SceneActorProfiles_GetEntryAddress(actor->profileId, actor->profileMode, GHOST_ANIM_FLY);
    Ghost_SelectDirectionalAnimation(actor, entry->value, variant, flags);
}

// fix.py best version (reprinted C)

// Remaining differences include octant-mask lifetime, control initialization and registers.

// confidence=low: turns one octant at animation events until reaching the requested heading.

void Ghost_TurnTowardHeading(struct ChaseActor *actor)
{
    struct SceneActorBody *motion = &actor->base.body;
    struct ActorAnim *sequence;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        s32 current = ((((s32)actor->base.body.direction) + 0x70) >> 5) & 7;
        s32 target = ((((s32)actor->base.nextDirection) + 0x70) >> 5) & 7;
        if (current == target) {
            actor->base.body.direction = actor->base.nextDirection;
            SceneActorChase_SetControl(actor, actor->base.onStanding, 0);
            actor->base.stepDone = 1;
            return;
        }
        target -= 8;
        {
            s32 k1 = 4;
            if (((u8)((current - target) & 7)) <= k1) {
                SceneActorChase_ClearWordFlags(&actor->base.behaviorFlags, 0x10000);
            } else {
                SceneActorChase_SetActorFlags(actor, 0x10000);
            }
        }
    }
    sequence = &((struct GhostVisual *)actor->base.drawable)->sequence.anim;
    {
        u16 *scale;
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
            Anim_SetDurationScale(&((struct GhostVisual *)actor->base.drawable)->sequence.anim,
                                  *scale);
        else
            Anim_SetFrameDurationScale(
                &((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile, *scale);
    }
    if (actor->base.frameCounter & 4) {
        u32 variant;
        u32 flags;
        SceneActorChase_SetControl(actor, actor->base.onEntry, 2);
        if (SceneActorTurn_ActorFlags(actor, 0x10000))
            motion->direction += 32;
        else
            motion->direction -= 32;
        Ghost_GetDirectionalFrame(motion->direction, &variant, &flags);
        sequence->count = 0;
        Ghost_SelectDirectionalAnimation(
            (void *)actor,
            SceneActorProfiles_GetEntryAddress(actor->base.profileId, actor->base.profileMode, GHOST_ANIM_FLY)
                ->value,
            variant, flags);
    }
}

// confidence=low: selects Ghost's waiting animation and marks the wait complete after 60 ticks.

void Ghost_UpdateWaitingAnimation(struct RoomActor *actor, s32 frame)
{
    struct SceneActorProfileEntry *entry;
    u32 variant, flags;
    SceneActorControl_TakeFlag(&actor->controlEntered);
    Ghost_GetDirectionalFrame(actor->body.direction, &variant, &flags);
    entry = SceneActorProfiles_GetEntryAddress(actor->profileId, actor->profileMode, GHOST_ANIM_WAIT);
    Ghost_SelectDirectionalAnimation(actor, entry->value, variant, flags);
    if (frame <= 29)
        SceneActorChase_SetReactionFlags(actor, 32);
    if (frame > 59)
        actor->stepDone = 1;
}

// confidence=low: recoil callback selects animation 15 and completes after sixty ticks.

void Ghost_UpdateRecoilAnimation(struct ChaseActor *actor, s32 tick)
{
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, GHOST_ANIM_RECOIL);
    }
    if (tick <= 29) {
        SceneActorChase_SetReactionFlags(actor, 32);
    }
    if (tick > 59) {
        actor->base.stepDone = 1;
    }
}

// confidence=low: damage stagger; sparks while flagged, then converges saved motion and returns to idle.

void Ghost_UpdateHitStagger(struct ChaseActor *actor, s32 tick)
{
    struct Ghost *context = actor->base.context;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        SceneActorStagger_Begin(actor);
        Ghost_EndPursuit(actor);
        Ghost_ReleasePlayer(actor);
        if (SceneActorChase_MotionFlags(actor, 8))
            Sound_PlaySong(0x12A);
    }
    if (SceneActorChase_MotionFlags(actor, 8) && Mod(tick, 12) == 0)
        SceneActorStagger_SpawnSparks(actor);
    if (SceneActorDisplacement_Step(&actor->base)) {
        actor->base.stepDone = 1;
        Ghost_EndPlayerSlowdown(actor);
        SceneActorChase_ClearMotionFlags(actor, 0x28);
        SceneActorChase_ClearWordFlags(&actor->base.behaviorFlags, 0x80);
        MonsterInit_SetStatusFlags(actor, 0x100000);
        Ghost_ReleasePlayer(actor);
        Ghost_SetFlags(context, GHOST_FLAG_PURSUING);
        context->giveUpTimer = context->giveUpDelay;
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 2, GHOST_BEHAVIOR_CHASE);
    }
}

void *Bestiary_GetEntryForActor(u32, u32);

void Bestiary_UnlockEntry(void *);

void SceneActorBehavior_CallDropScript(void *);

void SceneActorPlacement_PlayCategoryEventSound(void *);

static inline void Ghost_SetScriptValue(s32 value, s32 *entry)
{
    *entry = value;
}

// confidence=low: defeat control; emits debris sprites, runs the defeat script, then returns to idle.

void Ghost_UpdateDefeat(struct ChaseActor *actor)
{
    struct Ghost *context = actor->base.context;
    struct ContactPosition pieces[3];
    u16 script;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, GHOST_ANIM_DEFEAT);
        SceneActorPlacement_PlayCategoryEventSound(actor);
        actor->base.colliderA.flags |= CONTACT_COLLIDER_DISABLED;
        if (SceneActorChase_MotionFlags(actor, 8))
            Sound_PlaySong(0x12A);
        Ghost_EndPlayerSlowdown(actor);
        if (!SceneActorChase_MotionFlags(actor, 0x4000)) {
            s32 i;
            s32 count = Mod(Random_NextSample(), 3) + 1;
            for (i = 0; i < 3; i++) {
                pieces[i].x = actor->base.body.position.x;
                pieces[i].y = actor->base.body.position.y;
                pieces[i].z = actor->base.body.position.z;
            }
            EffectManager_SpawnParticlesAt(count, 0, context->particleStyle,
                                           &actor->base.body.position, pieces, 300, 120);
        }
    }
    if (!actor->base.restart)
        return;
    actor->base.stepDone = 1;
    SceneActorBehavior_CallDropScript(actor);
    script = actor->base.defeatScript;
    if (script) {
        s32 values[8];
        struct ScriptUtilityArguments arguments;
        Ghost_SetScriptValue(actor->base.body.position.x, &values[0]);
        Ghost_SetScriptValue(actor->base.body.position.y, &values[1]);
        Ghost_SetScriptValue(actor->base.body.position.z, &values[2]);
        Ghost_SetScriptValue(actor->base.scriptArguments[0], &values[3]);
        Ghost_SetScriptValue(actor->base.scriptArguments[1], &values[4]);
        Ghost_SetScriptValue(actor->base.scriptArguments[2], &values[5]);
        Ghost_SetScriptValue(actor->base.hitOwners, &values[6]);
        Ghost_SetScriptValue(actor->base.body.id, &values[7]);
        arguments.count = 8;
        arguments.values = values;
        Script_Call(script, &arguments);
    }
    {
        u32 mask = 0x4000;
        u16 *flags;
        u16 masked;
        u32 test = actor->base.motionFlags & mask;
        flags = &actor->base.motionFlags;
        if ((!test) && (((u32)(actor->base.category - 11)) > 2))
            Bestiary_UnlockEntry(
                Bestiary_GetEntryForActor(actor->base.category, actor->base.paletteOffset));
        masked = SceneActor_MaskedHalfword(0x4000, flags);
        if (!masked) {
            SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0x10);
            SceneActorChase_SetState(actor, SCENE_ACTOR_STATE_WITHDRAWN, 0, SCENE_ACTOR_WITHDRAWN_HIDE_OFFSCREEN);
        }
    }
}

static inline void Ghost_MakePolarMotion(struct ContactPosition *out, u32 angle, s32 speed)
{
    out->x = Math_ShiftTowardZero(gSineTable[(angle + 64) & 255] * speed, 12);
    out->y = 0;
    out->z = Math_ShiftTowardZero(gSineTable[angle & 255] * speed, 12);
}

void Centipede_ResetOscillation(void *);

void Anim_SetDurationScale(void *, u32);

void Anim_SetFrameDurationScale(void *, u32);

void Centipede_SelectWanderRoute(void *);

void Centipede_AdvanceMotionPhase(void *, s32);

void Centipede_UpdateSegmentPositions(void *, s32, s32);

void Centipede_UpdateOscillation(void *, s32, s32);

static inline u8 Ghost_ApproachCurvePosition(struct ChaseActor *actor,
                                             struct SceneActorMotionSubject *saved, s32 speed)
{
    struct SceneActorBody *motion = &actor->base.body;
    s16 dx = saved->position.x - (u16)motion->position.x;
    s16 dz = saved->position.z - (u16)motion->position.z;
    if ((dx < 0 ? -dx : dx) <= 32 && (dz < 0 ? -dz : dz) <= 32)
        return 1;
    if (dx || dz) {
        motion->direction = Math_Atan2(dx, dz);
        *(u16 *)&motion->motion.x +=
            Math_ShiftTowardZero(gSineTable[(motion->direction + 64) & 255] * speed, 12);
        *(u16 *)&motion->motion.z +=
            Math_ShiftTowardZero(gSineTable[motion->direction] * speed, 12);
    }
    return 0;
}

static inline void Ghost_UpdateAnimationSpeed(struct ChaseActor *actor)
{
    u16 *scale = SceneActorChase_PrepareAnimationScale(actor, 0xA02F);
    if (actor->base.drawableKind == 0)
        Anim_SetDurationScale(&((struct GhostVisual *)actor->base.drawable)->sequence.anim, *scale);
    else
        Anim_SetFrameDurationScale(
            &((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile, *scale);
}

static inline void Ghost_GetRouteEndpoint(struct GhostRouteCursor *path,
                                          struct ContactPosition *pos)
{
    struct SceneActorRoutePoint *point = path->cursor.point;
    pos->x = point->x;
    pos->z = path->cursor.point->z;
    pos->y = SceneActorTerrain_GetHeight(SceneActorTerrain_GetCellIndex(pos), pos);
}

// confidence=low: follows saved route points and renews a destination after arrival.

void Ghost_FlyToDestination(struct ChaseActor *actor)
{
    struct Ghost *body = actor->base.context;
    s32 speed;
    struct ContactPosition target;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        ZeroFill8(&body->motion);
        body->swayDirection = 1;
        actor->base.animationDurationScale = 64;
    }
    speed = Callback_InvokeActor(actor, actor->base.animationQuery.opaque);
    Ghost_UpdateAnimationSpeed(actor);
    Ghost_UpdateCurveSway(actor);
    if (Ghost_ApproachCurvePosition(actor, &body->curveTarget, speed) &&
        Ghost_AdvanceMovementCurve(actor)) {
        Ghost_MakePolarMotion(&body->motion, actor->base.body.direction, speed);
        if (Ghost_PickRandomRoutePoint(&body->route.cursor)) {
            Ghost_GetRouteEndpoint(&body->route, &target);
            Ghost_StartMovementToPosition(actor, &target);
        }
    }
    actor->base.stateTimer++;
}

// confidence=low: decays saved horizontal route motion before returning to pursuit or rest.

void Ghost_TurnToDestination(struct ChaseActor *actor)
{
    struct Ghost *context = actor->base.context;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered))
        SceneActorChase_SetControl(actor, actor->base.onEntry, 2);
    actor->base.body.motion.x += context->motion.x;
    actor->base.body.motion.z += context->motion.z;
    if (Mod(actor->base.stateTimer, 4) == 0) {
        context->motion.x >>= 1;
        context->motion.z >>= 1;
    }
    if (actor->base.stepDone) {
        u16 flags = SceneActor_MaskedHalfword(0x100, &actor->base.motionFlags);
        if (flags)
            SceneActorChase_SetPhase(actor, 2, GHOST_BEHAVIOR_CIRCLE);
        else
            SceneActorChase_SetBehavior(actor, GHOST_ACTION_IDLE);
    } else
        actor->base.stateTimer++;
}

void Ghost_IdleThenWander(struct ChaseActor *actor)
{
    struct Ghost *state = actor->base.context;
    struct ContactPosition destination;
    struct ContactPosition *target, *endpoint;
    struct ContactPosition *position;

    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        SceneActorChase_SetControl(actor, actor->base.onStanding, 0);
        state->hoverPhase = 0;
    }
    if ((s32)actor->base.stateTimer > 60) {
        struct SceneActorRouteCursor *route;

        route = &state->route.cursor;
        Ghost_PickRandomRoutePoint(route);
        target = &destination;
        target->x = route->point->x;
        target->z = route->point->z;
        {
            s32 cellX = target->x >> 8, cellZ = target->z >> 8;
            endpoint = target;
            target->y = SceneActorChase_HeightAt(Ghost_TerrainCell(cellX, cellZ), target);
        }

        Ghost_SetMovementEndpoints(actor, endpoint);
        Ghost_AdvanceMovementCurve(actor);
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, GHOST_ACTION_FLY);
        position = &actor->base.body.position;
        target = &destination;
        target->x -= position->x;
        endpoint->y -= position->y;
        endpoint->z -= position->z;

        actor->base.nextDirection = Math_Atan2(target->x, endpoint->z);
        ZeroFill8(&state->motion);
    }
    actor->base.stateTimer++;
}

// confidence=low: starts a random recoil then returns to the stored terrain endpoint.

void Ghost_Recoil(struct ChaseActor *actor)
{
    struct Ghost *context = actor->base.context;
    struct ContactPosition pos;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        u32 angle;
        SceneActorChase_SetControl(actor, Ghost_UpdateRecoilAnimation, GHOST_CONTROL_RECOIL);
        Ghost_EndPlayerSlowdown(actor);
        angle = (u8)Random_NextSample();
        ZeroFill8(&context->motion);
        actor->base.secondaryMotion.x = Math_ShiftTowardZero(gSineTable[angle] * 64, 12);
        actor->base.secondaryMotion.z =
            Math_ShiftTowardZero(gSineTable[(angle + 64) & 255] * 64, 12);
        actor->base.body.direction =
            Math_Atan2(actor->base.secondaryMotion.x, actor->base.secondaryMotion.z) - 128;
    }
    if (actor->base.stepDone) {
        Ghost_EndPursuit(actor);
        ZeroFill8(&actor->base.secondaryMotion);
        MonsterInit_SetState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, GHOST_ACTION_FLY);
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
        Ghost_PickRandomRoutePoint(&context->route.cursor);
        Ghost_GetRouteEndpoint(&context->route, &pos);
        Ghost_StartMovementToPosition(actor, &pos);
    } else
        ++actor->base.stateTimer;
}

static inline u32 Ghost_RandomHeading(const struct ChaseActor *actor)
{
    return (actor->base.tracking.heading + (Random_NextSample() & 63)) & 255;
}

static inline void Ghost_SetState(struct ChaseActor *actor, u8 phase, u8 behavior)
{
    actor->base.state = 0;
    actor->base.phase = phase;
    actor->base.behavior = behavior;
    actor->base.stateTimer = 0;
    actor->base.stateEntered = 1;
}

static inline s32 Ghost_LengthSquared(const struct ContactPosition *position)
{
    return position->x * position->x + position->z * position->z;
}

static inline void Ghost_AddPosition(struct ContactPosition *out,
                                     const struct ContactPosition *from)
{
    out->x += from->x;
    out->y += from->y;
    out->z += from->z;
}

// confidence=low: follows a finite curved route toward or away from the player.

void Ghost_Swoop(struct ChaseActor *actor)
{
    struct Ghost *ghost = actor->base.context;
    struct ContactPosition target;
    struct ContactPosition delta;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        ghost->curveIndex = 0;
        if (Ghost_TestFlags(ghost, GHOST_FLAG_SWOOP_AWAY)) {
            Ghost_MakePolarMotion(
                &target, (actor->base.tracking.heading + 128 + (Random_NextSample() & 63)) & 255,
                728);
            Ghost_AddPosition(&target, &actor->base.body.position);
        } else {
            target = ((struct SceneActorChasePlayer *)gPlayers[0])->target.position;
        }
        Chase_Delta(&delta, &actor->base.body.position, &target);
        ghost->approachDistance = SceneActorDisplacement_Quarter(Ghost_LengthSquared(&delta));
        Ghost_MakePolarMotion(&ghost->motion, Ghost_RandomHeading(actor), 32);
        Ghost_BuildMovementCurve(actor, &target);
        ghost->flightSpeed = 1;
        SceneActorReaction_EnableMotionFlags(0x100, &actor->base.motionFlags);
        actor->base.animationDurationScale = 32;
    }
    Chase_Delta(&delta, &actor->base.body.position, &ghost->curvePoints[ghost->curveIndex]);
    if (!Ghost_TestFlags(ghost, GHOST_FLAG_SWOOP_AWAY))
        MonsterInit_MaskColliderFlags(&actor->base.colliderB, ~CONTACT_COLLIDER_DISABLED);
    Ghost_EmitAfterimage(actor);
    if (Ghost_LengthSquared(&delta) > 1024) {
        actor->base.body.direction =
            Math_Atan2(ghost->curvePoints[ghost->curveIndex].x - actor->base.body.position.x,
                       ghost->curvePoints[ghost->curveIndex].z - actor->base.body.position.z);
        Ghost_MakePolarMotion(&delta, actor->base.body.direction, ghost->flightSpeed);
        actor->base.body.motion.x += delta.x;
        actor->base.body.motion.z += delta.z;
        ghost->motion = actor->base.body.motion;
    } else if ((++ghost->curveIndex) > 8) {
        actor->base.body.position.x = ghost->curvePoints[8].x;
        actor->base.body.position.z = ghost->curvePoints[8].z;
        HalfwordFlags_Clear(&actor->base.motionFlags, 0x100);
        ContactCollider_SetFlags(&actor->base.colliderB, CONTACT_COLLIDER_DISABLED);
        if (Ghost_TestFlags(ghost, GHOST_FLAG_SWOOP_AWAY)) {
            Ghost_SetState(actor, 0, GHOST_ACTION_IDLE);
            SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
            Ghost_ClearFlags(ghost, GHOST_FLAG_SWOOP_AWAY);
        } else {
            Ghost_SetState(actor, 2, GHOST_BEHAVIOR_CIRCLE);
            SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
        }
        return;
    }
    if (actor->base.paletteOffset == 0) {
        if ((Mod(actor->base.stateTimer, 8) == 0) && (ghost->flightSpeed <= 19))
            ++ghost->flightSpeed;
    } else if ((Mod(actor->base.stateTimer, 4) == 0) && (ghost->flightSpeed <= 19))
        ghost->flightSpeed += 2;
}

static void *sGhostActionHandlers[] = {
    Ghost_IdleThenWander, Ghost_TurnToDestination,   Ghost_FlyToDestination,
    Ghost_Recoil,   Ghost_Swoop,
};

void Ghost_InstallActionTable(struct ChaseActor *actor)
{
    actor->base.actionCallbacks = sGhostActionHandlers;
}

void Ghost_CommandReleasePlayer(struct ChaseActor *actor)
{
    if (!SceneActor_ActionsBlocked(actor) && Ghost_TestFlags(actor->base.context, GHOST_FLAG_SLOWING_PLAYER)) {
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, GHOST_ACTION_RECOIL);
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0x10);
        actor->base.colliderA.flags &= 0xFFFB;
    }
}

/* actor must be nonnull: its control context is loaded before the availability gate. */

void Ghost_RequestVisibility(struct ChaseActor *actor, const u16 *inputRequest)
{
    struct Ghost *state = actor->base.context;
    if (SceneActor_ActionsBlocked(actor))
        return;
    if (!SceneActor_MaskedHalfword(0x4000, &actor->base.motionFlags))
        return;
    if (inputRequest[1] == 0) {
        u32 mask = GHOST_FLAG_APPEARING;
        u32 *flags;
        u32 active;
        u32 *savedFlags;
        flags = &state->flags;
        active = *flags & mask;
        savedFlags = flags;
        if (!(SceneActorControl_TestFlags(active, ~0))) {
            if (SceneActorVisibility_IsHidden(actor)) {
                state->visibilityTimer = 0;
                {
                    u32 mask = ~(GHOST_FLAG_VANISHING | GHOST_FLAG_ALWAYS_HIDDEN);
                    *savedFlags = (*savedFlags & mask) | GHOST_FLAG_APPEARING;
                }
                Sound_PlaySong(0x21E);
                {
                    u32 mask = 0x800;
                    u16 *flags;
                    flags = &actor->base.placementFlags;
                    mask |= *flags;
                    *flags = mask;
                }
            }
        }
    } else {
        u32 mask = GHOST_FLAG_VANISHING;
        u32 *flags;
        u32 active;
        u32 *savedFlags;
        flags = &state->flags;
        active = *flags & mask;
        savedFlags = flags;
        if (!(SceneActorControl_TestFlags(active, ~0))) {
            if (!SceneActorVisibility_IsHidden(actor)) {
                state->visibilityTimer = 0;
                {
                    u32 mask = ~(GHOST_FLAG_APPEARING | GHOST_FLAG_ALWAYS_HIDDEN);
                    *savedFlags = (*savedFlags & mask) | GHOST_FLAG_VANISHING;
                }
                Sound_PlaySong(0x21E);
                {
                    u32 mask = 0x800;
                    u16 *flags;
                    flags = &actor->base.placementFlags;
                    mask |= *flags;
                    *flags = mask;
                }
            }
        }
    }
}

static inline void Ghost_EaseHeight(s32 target, s16 *height)
{
    *height += Div(target - *height, 10);
}

void Ghost_HoverAbovePlayer(struct ChaseActor *actor)
{
    struct Ghost *state = actor->base.context;
    u32 active = gPlayerPassageState;
    s32 special = 0;
    s32 offset;
    s32 target;
    if (active && gPlayerInteractionMode == 5)
        special = 1;
    if (special || gPlayers[0]->actionMode == 4)
        offset = 100;
    else
        offset = 220;
    if (actor->base.controlKind == 0x23) {
        target = gPlayers[0]->body.position.y + offset;
        Ghost_EaseHeight(target, &actor->base.body.position.y);
    } else {
        target = gPlayers[0]->body.position.y + offset +
                 VanargandProjectile_Scale((gSineTable[state->hoverPhase] << 5));
        Ghost_EaseHeight(target, &actor->base.body.position.y);
        state->hoverPhase += 2;
    }
}

void Ghost_UpdateCurveSway(struct ChaseActor *actor)
{
    struct Ghost *context = actor->base.context;
    if (context->sway > 0x140) {
        context->swayDirection = 0xff;
        context->sway = 0x140;
    } else if (context->sway < -0x140) {
        context->swayDirection = 1;
        context->sway = -0x140;
    }
    context->sway += context->swayDirection * 12;
}

u8 *Path_GetPointData(u8 *);

u8 Ghost_PickRandomRoutePoint(struct SceneActorRouteCursor *cursor)
{
    struct SceneActorRouteCursor *result = cursor;
    u8 pointIndex;
    if (cursor->definition->pointCount <= 1)
        return 0;
    pointIndex = Mod(FallingObject_Random(), cursor->definition->pointCount);
    if (pointIndex == cursor->pointIndex)
        pointIndex = Mod(pointIndex + 1, cursor->definition->pointCount);
    result->pointIndex = pointIndex;
    result->waitTimer = 0;
    result->point = (void *)(Path_GetPointData((void *)result->definition) +
                             result->pointIndex * sizeof(*result->point));
    return 1;
}

struct ChaseActor;

void SceneActorCollision_InitBody(struct ChaseActor *, void *, void *, void *, void *);

void Collider_SetAttackProperties(void *, s32, s32, s32, s32, s32);

void Ghost_InitColliders(struct ChaseActor *actor)
{
    union GhostColliderVector size, offset;
    u32 flags;
    size.packed.x = 16;
    size.packed.y = 64;
    size.packed.z = 16;
    offset.packed.x = 0;
    offset.packed.y = 0;
    offset.packed.z = 0;
    SceneActorCollision_InitBody(actor, &size, &offset, Ghost_OnBodyContact, actor);
    size.position.x = 24;
    size.position.y = 64;
    size.position.z = 24;
    offset.position.x = 0;
    offset.position.y = 0;
    offset.position.z = 0;
    flags = 0x2003;
    Collider_Init(&actor->base.colliderB, actor->base.body.id, flags, 0, 16, &size, &offset);
    Collider_SetAttackProperties(&actor->base.colliderB, 0, 0, 0, 0, 0);
    Collider_SetPosition(&actor->base.colliderB, &actor->base.body.position, 0);
    Collider_SetCallback(&actor->base.colliderB, Ghost_GrabPlayerOnContact, actor);
}

s32 Ghost_GetMoveSpeed(void)
{
    return 4;
}

void Ghost_SetMovementEndpoints(struct ChaseActor *actor, struct ContactPosition *destination)
{
    struct Ghost *context = actor->base.context;
    context->start = actor->base.body.position;
    context->end = *destination;
    context->curveTime = 0;
}

u8 Ghost_AdvanceMovementCurve(struct ChaseActor *actor)
{
    struct Ghost *ctx = actor->base.context;
    struct ContactPosition start, end;
    start = ctx->start;
    start.y = 0;
    end = ctx->end;
    end.y = 0;
    MovementCurve_InterpolatePosition(&ctx->curveTarget.position, &start, &end, 1, ctx->curveTime,
                                      0, ctx->sway);
    if (ctx->curveTime > 1023)
        return 1;
    ctx->curveTime += 128;
    return 0;
}

void Ghost_InitActorProfile(struct ChaseActor *actor)
{
    actor->base.profileId = SceneActorProfiles_FindOrAdd(0x17, 0);
}

void Ghost_ResetMovementState(struct ChaseActor *actor)
{
    struct Ghost *context = actor->base.context;
    context->curveTime = 0;
    context->hoverPhase = 0;
    context->swayDirection = 1;
    context->sway = 0;
    context->drainElapsed = 0;
    context->drainStart = 0;
    context->flags = actor->base.saved.privateFlags;
    context->previousPlayerPosition = gPlayers[0]->body.position;
    ZeroFill8(&context->start);
    ZeroFill8(&context->end);
    ZeroFill8(&context->motion);
    SceneActorAnimation_SelectDirectionalEntry(&actor->base, GHOST_ANIM_STAND);
    {
        struct SceneActorControlMotionDrawable *drawable = actor->base.drawable;
        DisplaySequence_StepState(drawable, &drawable->sequence);
    }
}

void Ghost_ReleasePlayer(struct ChaseActor *actor)
{
    struct Ghost *state = actor->base.context;
    MonsterInit_SetStatusFlags(actor, 0x100000);
    SceneActorChase_ClearWordFlags(&state->flags, 0x11);
    {
        (&actor->base.colliderA)->flags &= 0xFFFB;
    }
    {
        u32 mask = GHOST_FLAG_SLOWING_PLAYER;
        if (SceneActorChase_Test(state->flags, mask)) {
            Ghost_AdjustPlayerSlowdown(gPlayers[0], -GHOST_SLOWDOWN);
            {
                u32 *flags = &state->flags;
                u32 mask = ~GHOST_FLAG_SLOWING_PLAYER;
                *flags &= mask;
            }
        }
    }
}

void Ghost_GetDirectionalFrame(u16 heading, s32 *variant, s32 *flags)
{
    s32 octant = ((heading + 0x70) >> 5) & 7;
    if (octant > 4) {
        *variant = 8 - octant;
        *flags = 1;
    } else {
        *variant = octant;
        *flags = 0;
    }
}

void Ghost_StartMovementToPosition(struct ChaseActor *actor, struct ContactPosition *destination)
{
    struct Ghost *context = actor->base.context;
    struct ContactPosition delta;
    Ghost_SetMovementEndpoints(actor, destination);
    Ghost_AdvanceMovementCurve(actor);
    SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, GHOST_ACTION_TURN);
    Chase_Delta(&delta, &actor->base.body.position, destination);
    actor->base.nextDirection = Math_Atan2(delta.x, delta.z);
    ZeroFill8(&context->motion);
}

void Ghost_EndPursuit(struct ChaseActor *actor)
{
    struct Ghost *context = actor->base.context;
    u32 *actionFlags;
    u32 actionMask;
    struct SceneActorChaseTracking *tracking;
    u32 trackingMask;
    SceneActorChase_ClearMotionFlagComponent(actor, 0x100);
    tracking = &actor->base.tracking;
    trackingMask = ~8;
    tracking->flags &= trackingMask;
    actionFlags = &((struct Ghost *)actor->base.context)->flags;
    actionMask = ~GHOST_FLAG_PURSUING;
    *actionFlags = *actionFlags & actionMask;
    context->giveUpTimer = 0;
}

// confidence=low: when the idle flag is set and the delay expires, picks a random route point and starts moving to it.

static inline u16 Ghost_TestDestinationFlags(struct ChaseActor *actor, u32 mask)
{
    mask &= actor->base.motionFlags;
    return mask;
}

void Ghost_TickGiveUpPursuit(struct ChaseActor *actor)
{
    struct Ghost *state = actor->base.context;
    u8 ready;
    if (SceneActor_ActionsBlocked(actor))
        return;
    if (Ghost_TestDestinationFlags(actor, 0x120))
        return;
    ready = Ghost_TestFlags(state, GHOST_FLAG_PURSUING);
    if (!ready) {
        state->giveUpTimer = ready;
    } else if (state->giveUpTimer) {
        state->giveUpTimer--;
    } else {
        struct ContactPosition target;
        Ghost_PickRandomRoutePoint(&state->route.cursor);
        Ghost_GetRouteEndpoint(&state->route, &target);
        Ghost_StartMovementToPosition(actor, &target);
        Ghost_EndPursuit(actor);
        Ghost_ReleasePlayer(actor);
        SceneActorChase_SetState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, GHOST_ACTION_FLY);
    }
}

static inline u8 Ghost_GetReactionFlags(struct Ghost *state, u32 input, u32 **saved)
{
    u32 mask = input;
    u32 *flags = &state->flags;
    u32 tested;
    tested = *flags & mask;
    *saved = flags;
    if (tested)
        return 1;
    return 0;
}

static inline void Ghost_SetPlayerReactionState(struct ChaseActor *actor, u8 state, u8 phase,
                                                u32 behavior, u32 counter)
{
    u32 selected = behavior;
    actor->base.state = state;
    actor->base.phase = phase;
    actor->base.behavior = selected;
    actor->base.stateTimer = counter;
    actor->base.stateEntered = 1;
}

/* When the player moves within reach: the first time, start pursuing and circle the player
 * (phase 2, GHOST_BEHAVIOR_CIRCLE); while pursuing, swoop at them (GHOST_ACTION_SWOOP, ten
 * updates later at the earliest). Measured (docs/subsystems/monsters.md, Ghost). */

void Ghost_ReactToPlayerMovement(struct ChaseActor *actor)
{
    struct Ghost *state;
    struct ContactPosition delta;
    s32 height;
    u32 active;
    u32 *savedFlags;
    struct SceneActorReactionMotion *reaction;
    if (SceneActor_ActionsBlocked(actor))
        return;
    if (SceneActorChase_QueryMotionFlags(actor, 0x20))
        return;
    state = actor->base.context;
    {
        u8 **slots;
        slots = &(*(u8 **)gPlayers);
        Chase_Delta(&delta, (const void *)&state->previousPlayerPosition,
                    (const void *)&gPlayers[0]->body.position);
    }
    state->previousPlayerPosition = gPlayers[0]->body.position;
    if (state->reactionDelay) {
        state->reactionDelay--;
        return;
    }
    if (SceneActorChase_QueryMotionFlags(actor, 0x100))
        return;
    if (!delta.x && !delta.z)
        return;
    reaction = (void *)&actor->base.tracking.target;
    if (!SceneActorStimulus_TestMotion(reaction, 2))
        return;
    {
        u32 mask = ~2;
        reaction->flags = mask & reaction->flags;
    }
    height = actor->base.body.position.y - gPlayers[0]->body.position.y;
    if (height < 0)
        height = -height;
    if (height > 512)
        return;
    if (actor->base.tracking.distance >= actor->base.tracking.limit)
        return;
    active = Ghost_GetReactionFlags(state, GHOST_FLAG_PURSUING, &savedFlags);
    if (active) {
        if (gPlayers[0]->energy == 0)
            return;
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, GHOST_ACTION_SWOOP);
        state->giveUpTimer = state->giveUpDelay;
    } else {
        WordFlags_Set(0x10, savedFlags);
        Ghost_SetPlayerReactionState(actor, active, 2, GHOST_BEHAVIOR_CIRCLE, active);
        state->giveUpTimer = state->giveUpDelay;
        state->reactionDelay = 10;
    }
}

u32 Ghost_GetControlStatus(void)
{
    return 0;
}

void Ghost_OnControlCleanup(void)
{
}

/* Tentative palette resource word shared by all four afterimages. */

void Ghost_SetAfterimagePaletteWord(struct ChaseActor *actor, u32 value)
{
    struct Ghost *ghost = actor->base.context;
    s32 i;
    for (i = 3; i >= 0; i--)
        ghost->afterimages[i].sequence.animation.paletteWord = value;
}

void Ghost_InitAfterimages(struct ChaseActor *actor)
{
    struct Ghost *state = actor->base.context;
    struct GhostVisualSequence *animation = &state->afterimages[0].sequence;
    struct ActorSprite *sprite = &state->afterimages[0].sprite;
    s32 i;
    /* agbcc retains independent sprite and sequence cursors in the original. */
    for (i = 0; i < 4; i++) {
        AnimData_Load(&animation->animation, 0xD637);
        Sprite_Init(sprite, &animation->animation, 0);
        AnimData_SelectPaletteBank(&animation->animation, 0x1EE);
        state->afterimages[i].sequence.resource = ScriptProc_Start(0x922E, 0x29FB);
        sprite->flags = 0x201;
        animation->lifetime = 0;
        animation = (void *)((u8 *)animation + sizeof(struct GhostVisual));
        sprite = (void *)((u8 *)sprite + sizeof(struct GhostVisual));
    }
    state->nextAfterimage = 0;
    state->afterimageInterval = 2;
}

static inline u32 Ghost_GetFrameFactor(u16 v)
{
    return DisplaySequence_MaskCommand(v, 15);
}

// confidence=low: refreshes one of four timed Ghost afterimage sprites at the actor's position.

inline static void Ghost_StepAfterimage(struct ActorSprite *o, struct ActorAnim *a,
                                        struct GhostVisual *visual)
{
    const u16 *entry;
    u8 done;
    entry = a->data + a->frame;
    o->frame = (*entry) >> 6;
    {
        union DisplaySequenceControl control;
        u32 bit, first;
        control.raw = a->flags;
        bit = 1;
        first = (u8)(control.raw & bit);
        if (first != ((((*entry) & 0x30) >> 4) & bit))
            o->flags |= 4;
        else
            o->flags &= ~4;
    }
    {
        union DisplaySequenceControl control;
        u32 bit, first;
        control.raw = a->flags;
        bit = 2;
        first = (u8)(control.raw & bit);
        if (first != ((((*entry) & 0x30) >> 4) & bit))
            o->flags |= 8;
        else
            o->flags &= ~8;
    }
    if (++a->timer >= a->rate) {
        a->timer = 0;
        if (a->flags & 4) {
            if (a->frame == 0) {
                if (a->flags & 8) {
                    a->timer = a->rate;
                } else {
                    a->frame = a->count - 1;
                }
                done = 1;
            } else {
                a->frame--;
                done = 0;
            }
        } else if ((++a->frame) >= a->count) {
            if ((u8)(a->flags & 8)) {
                a->timer = a->rate;
                a->frame = a->count - 1;
                done = 1;
            } else {
                a->frame = 0;
                done = 1;
            }
        } else
            done = 0;
        entry = a->data + a->frame;
        a->factor = Ghost_GetFrameFactor(*entry);
        a->rate = (a->factor * a->scale) >> 6;
        if (!a->rate)
            a->rate = 1;
    } else
        done = 0;
}

void Ghost_EmitAfterimage(struct ChaseActor *actor)
{
    struct Ghost *context = actor->base.context;
    u32 variant;
    u32 flags;
    if (Mod(actor->base.frameCounter, context->afterimageInterval) == 0) {
        Ghost_GetDirectionalFrame(actor->base.body.direction, &variant, &flags);
        {
            struct ActorAnim *source = &((struct GhostVisual *)actor->base.drawable)->sequence.anim;
            u32 sequence = source->unused;
            Anim_SetSequence(&context->afterimages[context->nextAfterimage].sequence.anim,
                             context->afterimages[context->nextAfterimage].sequence.resource, sequence,
                             (u8)variant, (u8)flags);
        }
        Ghost_StepAfterimage(&context->afterimages[context->nextAfterimage].sprite,
                             &context->afterimages[context->nextAfterimage].sequence.anim,
                             &context->afterimages[context->nextAfterimage]);
        {
            u32 offset = context->nextAfterimage * sizeof(struct GhostVisual);
            struct ContactPosition *base = (void *)&context->afterimages[0].sprite.x;
            struct ContactPosition *position = (void *)((u8 *)base + offset);
            *position = actor->base.body.position;
        }
        context->afterimages[context->nextAfterimage].sprite.flags &= ~1;
        context->afterimages[context->nextAfterimage].sequence.lifetime = 8;
        if ((++context->nextAfterimage) > 3)
            context->nextAfterimage = 0;
    }
}

void Ghost_TickAfterimages(struct ChaseActor *actor)
{
    struct Ghost *context = actor->base.context;
    s32 i;
    for (i = 0; i < 4; i++) {
        if (context->afterimages[i].sequence.lifetime) {
            if (--context->afterimages[i].sequence.lifetime == 0)
                context->afterimages[i].sprite.flags |= 1;
        }
    }
}

void Ghost_RemoveAfterimages(struct Ghost *context)
{
    s32 i;
    for (i = 0; i < 4; i++)
        Sprite_Remove(&context->afterimages[i].sprite);
}

static inline void Ghost_InterpolatePoint(struct ContactPosition *out,
                                          struct ContactPosition *start,
                                          struct ContactPosition *end, s32 tx, s32 tz, s32 t)
{
    struct ContactPosition offset;
    struct ContactPosition acc;
    s32 q, p, twiceP, thriceQ, tangent, h11;
    s32 scaled, value;
    Vanargand_Difference(&offset, end, start);
    ZeroFill8(&acc);
    q = MovementCurve_TruncateFixed10(t * t);
    p = MovementCurve_TruncateFixed10(q * t);
    twiceP = p * 2;
    thriceQ = q * 3;
    tangent = (p - 2 * q + t) * tz;
    h11 = p - q;
    scaled = ((twiceP - thriceQ + 1) * acc.x) * tx;
    value = (thriceQ - twiceP) * offset.x;
    value = scaled + value + tangent + h11;
    out->x = start->x + MovementCurve_TruncateFixed10(value);
    scaled = ((twiceP - thriceQ + 1) * acc.y) * tx;
    value = (-twiceP + thriceQ) * offset.y;
    value = scaled + value + tangent + h11;
    out->y = start->y + MovementCurve_TruncateFixed10(value);
    scaled = ((twiceP - thriceQ + 1) * acc.z) * tx;
    value = (-twiceP + thriceQ) * offset.z;
    value = scaled + value + tangent + h11;
    out->z = start->z + MovementCurve_TruncateFixed10(value);
}

void Ghost_BuildMovementCurve(struct ChaseActor *actor, struct ContactPosition *target)
{
    struct Ghost *ghost = actor->base.context;
    struct ContactPosition start;
    struct ContactPosition end;
    s32 step, tx, tz, i;

    start = actor->base.body.position;
    end = *target;
    start.y = 0;
    end.y = 0;
    step = Div(0x400, 8);
    tx = ghost->motion.x << 7;
    tz = ghost->motion.z << 7;
    for (i = 0; i < 8; i++) {
        s32 next = i + 1;
        struct ContactPosition *out =
            (struct ContactPosition *)(i * sizeof(ghost->curvePoints[0]) + (u32)ghost);
        out = ((struct Ghost *)out)->curvePoints;
        Ghost_InterpolatePoint(out, &start, &end, tx, tz, step * next);
    }
    ghost->curvePoints[8] = end;
}

static inline void Hide(struct ChaseActor *input)
{
    struct ChaseActor *actor = input;
    {
        u32 *flags = actor->base.drawable;
        u32 value = *flags;
        *flags = value | 1;
    }
    {

        ActorShadow_Disable(actor->base.shadow);
    }
}

static inline void Show(struct ChaseActor *input)
{
    struct ChaseActor *actor = input;
    {
        u32 *flags = actor->base.drawable;
        u32 value = *flags;
        *flags = value & ~1;
    }
    {

        ActorShadow_Enable(actor->base.shadow);
    }
}

// confidence=low: flickers the drawable and shadow during a pending visibility transition.

void Ghost_TickVisibilityTransition(struct ChaseActor *actor)
{
    struct Ghost *state;
    if (SceneActor_ActionsBlocked(actor))
        return;
    {

        u32 mask;
        state = actor->base.context;
        mask = 0x60;
        if (!(SceneActorControl_TestFlags(state->flags, mask)))
            return;
    }
    {
        /* The engine flags are tested here, but the result goes unused. */
        u8 ignored = SceneActorControl_TestFlags(gEngineFlags, 0x4800);
        u32 counter;
        counter = (u32)state->visibilityTimer << 16;
        if ((counter >> 16) <= 19) {
            if ((u8)(counter >> 18) & 1)
                Show(actor);
            else
                Hide(actor);
        } else if ((counter >> 16) <= 29) {
            if ((u8)(counter >> 17) & 1)
                Show(actor);
            else
                Hide(actor);
        } else {
            u32 mask = GHOST_FLAG_APPEARING;
            u32 *flags;
            u32 active;
            active = state->flags & mask;
            flags = &state->flags;
            if (SceneActorControl_TestFlags(active, ~0)) {
                ((struct ActorSprite *)actor->base.drawable)->flags &= ~1;
                {
                    u32 mask = ~GHOST_FLAG_APPEARING;
                    *flags &= mask;
                }
                ActorShadow_Enable(actor->base.shadow);
            } else {
                u32 *field = actor->base.drawable;
                *field = (*field) | 1;
                {
                    u32 mask = ~GHOST_FLAG_VANISHING;
                    *flags &= mask;
                }
                ActorShadow_Disable(actor->base.shadow);
            }
        }
    }
    state->visibilityTimer++;
}

void Ghost_TickTouchReveal(struct ChaseActor *actor)
{
    struct Ghost *context = actor->base.context;
    if (SceneActor_ActionsBlocked(actor))
        return;
    if (SceneActorChase_Test(gEngineFlags, 0x4800)) {
        DEBUG_PRINT();
    }
    if (context->touchRevealFrames) {
        ((struct ActorSprite *)actor->base.drawable)->flags &= ~1;
        context->touchRevealFrames--;
    }
}

void Ghost_EndPlayerSlowdown(struct ChaseActor *actor)
{

    if (Ghost_TestFlags(actor->base.context, GHOST_FLAG_SLOWING_PLAYER)) {
        Ghost_AdjustPlayerSlowdown(gPlayers[0], -GHOST_SLOWDOWN);
        {
            u32 *flags = &((struct Ghost *)actor->base.context)->flags;
            u32 mask = ~GHOST_FLAG_SLOWING_PLAYER;
            *flags = *flags & mask;
        }
    }
}

void Ghost_TickAttachmentTimer(struct ChaseActor *actor)
{
    if (!SceneActor_ActionsBlocked(actor)) {
        s16 timer = actor->base.attachmentTimer;
        if (timer > 0)
            actor->base.attachmentTimer = timer - 1;
    }
}

static inline u32 Ghost_ReadMotionFlags(struct ChaseActor *actor, u32 inputMask)
{
    u32 mask = inputMask;
    u16 *flags = &actor->base.motionFlags;
    return *flags & mask;
}

static inline u8 Ghost_IsLocalPlayerRevealing(void)
{
    struct Player *p = gPlayers[0];
    if (p) {
        u32 state = p->active;
        u32 result = 0;
        if (state && p->sceneMode == 4)
            result = 1;
        return result;
    }
    return 0;
}

static inline u8 Ghost_IsGlobalRevealActive(void)
{
    u32 state = gPlayerPassageState;
    u32 result = 0;
    if (state && gPlayerInteractionMode == 4)
        result = 1;
    return result;
}

static inline u32 Ghost_ReadPlayerRevealFlag(struct Player *p)
{
    return WordFlags_Test(&p->actionFlags, 0x10);
}

u32 Ghost_UpdateVisibility(struct ChaseActor *actor)
{
    struct ChaseActor *saved = actor;
    struct Ghost *ctx;
    (&actor->base.colliderB)->flags |= 4;
    if (Ghost_ReadMotionFlags(actor, 0x4000)) {
        if (Ghost_TestFlags((void *)actor, GHOST_FLAG_ALWAYS_HIDDEN)) {
            *((u32 *)actor->base.drawable) |= 1;
            ActorShadow_Disable(actor->base.shadow);
            {
                s8 mask = ~GHOST_FLAG_APPEARING;
                u32 *flags = &((struct Ghost *)saved)->flags;
                *flags &= mask;
            }
        } else
            Ghost_TickVisibilityTransition(actor);
        Ghost_TickAttachmentTimer(actor);
        {
            Ghost_HoverAbovePlayer(actor);

            return 1;
        }
    }
    ctx = actor->base.context;
    if (!SceneActor_ActionsBlocked(actor)) {
        s32 reveal;
        if (SceneActorChase_Test(gEngineFlags, 0x4800))
            DEBUG_PRINT();
        if (Ghost_TestFlags(ctx, GHOST_FLAG_WORLD_FLAG_LIGHT)) {
            reveal = GameState_TestWorldFlags(0x20);
        } else
            reveal = gGameState->sunLevel;
        if (reveal > 0) {
            u32 mode;
            if (gEngineFlags & 0x800)
                mode = Ghost_IsLocalPlayerRevealing();
            else {
                if (gWeatherCollisionTimer > 0)
                    goto hide;
                if (gPlayers[0] && Ghost_ReadPlayerRevealFlag(gPlayers[0]))
                    goto hide;
                mode = Ghost_IsGlobalRevealActive();
            }
            if (mode)
                goto hide;
            if (!Ghost_TestFlags(ctx, GHOST_FLAG_VANISHING)) {
                u32 hidden = SceneActorVisibility_IsHidden(actor);
                if (!hidden) {
                    ctx->visibilityTimer = hidden;
                    Ghost_ClearFlags(ctx, GHOST_FLAG_APPEARING);
                    Ghost_SetFlags(ctx, GHOST_FLAG_VANISHING);
                }
            }
        } else {
        hide:
            if (!Ghost_TestFlags(ctx, GHOST_FLAG_APPEARING)) {
                if ((u8)SceneActorVisibility_IsHidden(actor)) {
                    ctx->visibilityTimer = 0;
                    Ghost_ClearFlags(ctx, GHOST_FLAG_VANISHING);
                    Ghost_SetFlags(ctx, GHOST_FLAG_APPEARING);
                }
            }
        }
    }
    Ghost_TickVisibilityTransition(actor);
    Ghost_TickTouchReveal(actor);
    Ghost_TickGiveUpPursuit(actor);
    Ghost_ReactToPlayerMovement(actor);
    Ghost_HoverAbovePlayer(actor);

    return 1;
}

u8 SceneActorBehavior_IsNearParticipant(struct ChaseActor *);

u32 Ghost_UpdateColliderPositions(struct RoomActor *actor)
{
    struct ContactPosition *position;
    Ghost_TickAfterimages(actor);
    {
        u32 mask = 0x20;

        if (actor->motionFlags & mask)
            return 1;
    }
    if (actor->motionFlags & 0x110)
        goto secondary;
    {
        u32 near = (u32)SceneActorBehavior_IsNearParticipant((void *)actor) << 24;
        position = (void *)actor;
        position = &((struct RoomActor *)position)->body.position;
        if (!near || SceneActorTurn_Flags(&actor->motionFlags, 6)) {
            Collider_SetPosition(&actor->colliderA, position, 0);
            return 1;
        }
    }
secondary: {
    struct ContactCollider *collider = &actor->colliderB;
    u32 flags = collider->flags;
    u32 disabled = 4;
    disabled &= flags;
    position = (void *)actor;
    position = &((struct RoomActor *)position)->body.position;
    if (!disabled) {
        Collider_SetPosition(collider, position, 0);
        Collider_Refresh(collider);
    }
}
    Collider_SetPosition(&actor->colliderA, position, 0);
    return 1;
}

static inline void Ghost_UpdateAnimationScale(struct ChaseActor *actor, u16 *flags)
{
    u16 *scale = SceneActorChase_PrepareAnimationScale(actor, 0xA02F);
    if (actor->base.drawableKind == 0)
        Anim_SetDurationScale(&((struct GhostVisual *)actor->base.drawable)->sequence.anim, *scale);
    else
        Anim_SetFrameDurationScale(
            &((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile, *scale);
}

static inline void Ghost_SavePlayerPosition(struct ContactPosition *out, struct Player **players)
{
    struct Player **source = players;
    *out = *(struct ContactPosition *)&(*source)->body.position;
}

/* Follow the drained player's displacement until the drain finishes. */

static inline u16 *Ghost_BeginPlayerFollow(struct ChaseActor *actor, struct Ghost *context)
{
    u8 taken = SceneActorControl_TakeFlag(&actor->base.stateEntered);
    if (taken) {
        SceneActorChase_SetControl(actor, Ghost_UpdateDrainControl, GHOST_CONTROL_DRAIN);
        Ghost_SavePlayerPosition(&context->start, gPlayers);
        SceneActorChase_OrHalfFlags(&actor->base.motionFlags, 0x100);
        SceneActorChase_SetActorFlags(actor, 0x2000000);
        actor->base.body.direction = actor->base.tracking.heading;
    }
    return &actor->base.motionFlags;
}

void Ghost_DrainPlayer(struct ChaseActor *actor)
{
    struct Ghost *context = actor->base.context;
    struct ContactPosition delta;
    u16 *flags = Ghost_BeginPlayerFollow(actor, context);
    u32 scale;
    scale = 64;
    actor->base.paletteTimer = scale;
    Chase_Delta(&delta, &context->start, &gPlayers[0]->body.position);
    actor->base.body.motion.x += delta.x;
    actor->base.body.motion.z += delta.z;
    context->start = *(&gPlayers[0]->body.position);
    Ghost_UpdateAnimationScale(actor, flags);
    if (actor->base.stepDone || (gPlayers[0]->energy == 0)) {
        Sound_PlaySong(0x3CC);
        Chase_SetBehavior(actor, GHOST_ACTION_RECOIL);
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0x10);
        MonsterInit_MaskColliderFlags(&actor->base.colliderA, ~CONTACT_COLLIDER_DISABLED);
    } else {
        ++actor->base.stateTimer;
    }
}

// confidence=low: follows nine stored route points and retargets around the player; action role tentative.

void Ghost_CirclePlayer(struct ChaseActor *actor)
{
    struct Ghost *ghost = actor->base.context;
    struct ContactPosition delta, target;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        u32 angle;
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        ghost->curveIndex = 0;
        target = ((struct SceneActorChasePlayer *)gPlayers[0])->target.position;
        angle = Random_NextSample() & 255;
        Ghost_MakePolarMotion(&delta, angle, 512);
        target.x += delta.x;
        target.z += delta.z;
        Chase_Delta(&delta, &actor->base.body.position, &target);
        Ghost_MakePolarMotion(&ghost->motion, Ghost_RandomHeading(actor), 32);
        Ghost_BuildMovementCurve(actor, &target);
        ghost->flightSpeed = 1;
    }
    Chase_Delta(&delta, &actor->base.body.position, &ghost->curvePoints[ghost->curveIndex]);
    Ghost_EmitAfterimage(actor);
    if (Ghost_LengthSquared(&delta) > 1024) {
        actor->base.body.direction =
            Math_Atan2(ghost->curvePoints[ghost->curveIndex].x - actor->base.body.position.x,
                       ghost->curvePoints[ghost->curveIndex].z - actor->base.body.position.z);
        Ghost_MakePolarMotion(&delta, actor->base.body.direction, ghost->flightSpeed);
        actor->base.body.motion.x += delta.x;
        actor->base.body.motion.z += delta.z;
        ghost->motion = actor->base.body.motion;
    } else if (++ghost->curveIndex > 8) {
        Chase_Delta(&ghost->motion, &actor->base.body.position, &ghost->curvePoints[8]);
        ghost->motion.y = 0;
        actor->base.body.position.x = ghost->curvePoints[8].x;
        actor->base.body.position.z = ghost->curvePoints[8].z;
        ghost->curveIndex = 0;
        target = ((struct SceneActorChasePlayer *)gPlayers[0])->target.position;
        Ghost_MakePolarMotion(&delta, Ghost_RandomHeading(actor), 512);
        target.x += delta.x;
        target.z += delta.z;
        Chase_Delta(&delta, &actor->base.body.position, &target);
        Ghost_BuildMovementCurve(actor, &target);
        ghost->flightSpeed >>= 1;
        return;
    }
    if (actor->base.paletteOffset == 0) {
        if (Mod(actor->base.stateTimer, 16) == 0 && ghost->flightSpeed <= 11)
            ++ghost->flightSpeed;
    } else {
        if (Mod(actor->base.stateTimer, 8) == 0 && ghost->flightSpeed <= 11)
            ghost->flightSpeed += 2;
    }
    ++actor->base.stateTimer;
}

// confidence=low: follows nine stored route points and retargets around the player; action role tentative.

void Ghost_ChasePlayer(struct ChaseActor *actor)
{
    struct Ghost *ghost = actor->base.context;
    struct ContactPosition delta, target;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        u32 angle;
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        ghost->curveIndex = 0;
        target = ((struct SceneActorChasePlayer *)gPlayers[0])->target.position;
        angle = Random_NextSample() & 255;
        Ghost_MakePolarMotion(&delta, angle, 512);
        target.x += delta.x;
        target.z += delta.z;
        Chase_Delta(&delta, &actor->base.body.position, &target);
        Ghost_MakePolarMotion(&ghost->motion, Ghost_RandomHeading(actor), 32);
        Ghost_BuildMovementCurve(actor, &target);
        ghost->flightSpeed = 1;
    }
    Chase_Delta(&delta, &actor->base.body.position, &ghost->curvePoints[ghost->curveIndex]);
    Ghost_EmitAfterimage(actor);
    if (Ghost_LengthSquared(&delta) > 1024) {
        actor->base.body.direction =
            Math_Atan2(ghost->curvePoints[ghost->curveIndex].x - actor->base.body.position.x,
                       ghost->curvePoints[ghost->curveIndex].z - actor->base.body.position.z);
        Ghost_MakePolarMotion(&delta, actor->base.body.direction, ghost->flightSpeed);
        actor->base.body.motion.x += delta.x;
        actor->base.body.motion.z += delta.z;
        ghost->motion = actor->base.body.motion;
    } else if (++ghost->curveIndex > 8) {
        Chase_Delta(&ghost->motion, &actor->base.body.position, &ghost->curvePoints[8]);
        ghost->motion.y = 0;
        actor->base.body.position.x = ghost->curvePoints[8].x;
        actor->base.body.position.z = ghost->curvePoints[8].z;
        ghost->curveIndex = 0;
        target = ((struct SceneActorChasePlayer *)gPlayers[0])->target.position;
        Ghost_MakePolarMotion(&delta, Ghost_RandomHeading(actor), 256);
        target.x += delta.x;
        target.z += delta.z;
        Chase_Delta(&delta, &actor->base.body.position, &target);
        Ghost_BuildMovementCurve(actor, &target);
        return;
    }
    if (Mod(actor->base.stateTimer, 16) == 0 && ghost->flightSpeed <= 17)
        ++ghost->flightSpeed;
    ++actor->base.stateTimer;
}

static void *sGhostBehaviorHandlers[] = {
    Ghost_DrainPlayer,
    Ghost_CirclePlayer,
    Ghost_ChasePlayer,
};

void Ghost_InstallBehaviorTable(struct ChaseActor *actor)
{
    actor->base.behaviorCallbacks = sGhostBehaviorHandlers;
}

void Ghost_ApproachPlayer(struct ChaseActor *actor)
{
    struct Ghost *state = actor->base.context;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        SceneActorChase_SetControl(actor, Ghost_UpdateWaitingAnimation, 10);
        SceneActorReaction_EnableMotionFlags(0x100, &actor->base.motionFlags);
        state->giveUpTimer = state->giveUpDelay;
    }
    if (actor->base.stepDone)
        Ghost_StartMovementToPosition(actor, &gPlayers[0]->body.position);
    else
        actor->base.stateTimer++;
}

void Ghost_WanderAfterLosingTarget(struct ChaseActor *actor)
{
    struct Ghost *state = actor->base.context;
    struct ContactPosition destination;
    struct ContactPosition *target, *endpoint;
    struct ContactPosition *position;

    SceneActorControl_TakeFlag(&actor->base.stateEntered);
    if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque))
        return;
    if ((s32)actor->base.stateTimer > 60) {
        struct SceneActorRouteCursor *route;

        route = &state->route.cursor;
        Ghost_PickRandomRoutePoint(route);
        target = &destination;
        target->x = route->point->x;
        target->z = route->point->z;
        {
            s32 cellX = target->x >> 8, cellZ = target->z >> 8;
            endpoint = target;
            target->y = SceneActorChase_HeightAt(Ghost_TerrainCell(cellX, cellZ), target);
        }

        Ghost_SetMovementEndpoints(actor, endpoint);
        Ghost_AdvanceMovementCurve(actor);
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, GHOST_ACTION_TURN);
        position = &actor->base.body.position;
        target = &destination;
        target->x -= position->x;
        endpoint->y -= position->y;
        endpoint->z -= position->z;

        actor->base.nextDirection = Math_Atan2(target->x, endpoint->z);
        ZeroFill8(&state->motion);
        return;
    }
    actor->base.stateTimer++;
}

static void *sGhostAltBehaviorHandlers[] = {
    Ghost_ApproachPlayer,
    Ghost_WanderAfterLosingTarget,
};

void Ghost_InstallAlertTable(struct ChaseActor *actor)
{
    actor->base.alertCallbacks = sGhostAltBehaviorHandlers;
}

void Ghost_UpdateFacingTrigger(struct ChaseActor *actor)
{
    struct Ghost *context = actor->base.context;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered))
        SceneActorChase_SetControl(actor, actor->base.onStanding, 0);
    {
        u32 mask = 0x800;
        actor->base.placementFlags = mask | actor->base.placementFlags;
    }
    actor->base.body.direction = actor->base.tracking.heading;
    if (gPadState[0].pressed & A_BUTTON) {
        if (((u8 **)gPlayers)[0]) {
            s32 own = ((actor->base.body.direction + 0x20) & 0xFF) >> 5;
            s32 player = (((u8)gPlayers[0]->body.direction + 0x20) & 0xFF) >> 5;
            s32 diff = ((own + 4) & 7) - player;
            if (diff < 0)
                diff = -diff;
            if (diff <= 1 && actor->base.tracking.distance < context->talkRangeSquared &&
                !(gEngineFlags & 0x200) && !Flags_MaskedWord(4, gPlayerSlotStatus)) {
                SceneActorChase_SetState(actor, SCENE_ACTOR_STATE_SCRIPTED, 0, 0);
                SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0x10);
                Script_Call(context->talkScript, 0);
                return;
            }
        }
    }
    actor->base.stateTimer++;
}

void Ghost_UpdateTriggerControl(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeStateEntry(actor)) {
        SceneActorChase_SetControl(actor, actor->base.onStanding, 0);
    } else {
        MonsterInit_SetMotionFlags(actor, 0x800);
        if (actor->base.stateTimer == 0)
            Trigger_ConsumePending(actor->base.receiver, 1);
        actor->base.stateTimer++;
    }
}

void SceneActorControl_BeginIdleControl(struct ChaseActor *);
void SceneActorControl_UpdateSavedControlPhase(struct ChaseActor *);
void SceneActorControl_UpdateTriggerApproach(struct ChaseActor *);
void SceneActorControl_UpdateTriggerPhase(struct ChaseActor *);
void SceneActorControl_UpdateCallbackTrigger(struct ChaseActor *);
static void *sGhostReactionHandlers[] = {
    Ghost_UpdateFacingTrigger,
    SceneActorControl_BeginIdleControl,
    SceneActorControl_UpdateSavedControlPhase,
    SceneActorControl_UpdateTriggerApproach,
    SceneActorControl_UpdateTriggerPhase,
    SceneActorControl_UpdateCallbackTrigger,
};

void Ghost_InstallScriptedTable(struct ChaseActor *actor)
{
    actor->base.scriptedCallbacks = sGhostReactionHandlers;
}

void SceneActorControl_DispatchControl(u8 *);

u32 Ghost_OnBehaviorUpdate(struct ChaseActor *actor)
{
    u32 i;
    void **t;
    Ghost_UpdateVisibility(actor);
    i = actor->base.state;
    t = actor->base.stateCallbacks;
    Callback_InvokeActor(actor, t[i]);
    SceneActorControl_DispatchControl(actor);
    Ghost_UpdateColliderPositions(actor);
    return 1;
}

void SceneActor_UpdateActiveCallbacks(u8 *);

u32 Ghost_OnActorUpdate(struct ChaseActor *actor)
{
    actor->base.tracking.target = &((struct SceneActorChasePlayer *)gPlayers[0])->target;
    SceneActor_UpdateActiveCallbacks(actor);
    return 0;
}

/* Ghost_Destroy: Ivy_Destroy shape; removes the ghost auxiliary sprites first (ported by relatives.py, fixed by hand; provisional name) */

void Anim_Remove(void *);

void SceneMessages_UnregisterReceiver(void *);

void Shadow_Destroy(void *);

void TerrainOverlay_QueueRemoveActor(void *);

void SceneBody_Unregister(void *);

void SceneActorRegistry_UnlinkActor(void *);

u32 Ghost_Destroy(struct ChaseActor *actor)
{
    u8 *drawable;

    Ghost_RemoveAfterimages(actor);
    drawable = actor->base.drawable;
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

void SceneActorRegistry_SetObjectContext(void *, void *, u32, void *);

s32 Route_GetCurrentPointFacing(void *);

void SceneActorBehavior_InitializeShadow(void *);

void SceneActorTerrain_ReadScriptParameters(void *);

void SceneActorPlacement_HideActor(void *, u32);

void SceneActorBehavior_InstallCallbackTables(void *);

u8 SceneActorRegistry_LinkActor(void *);

void SceneActorReaction_OnEnemyDefault(void);

void SceneActorReaction_SinkAndRemove(void);

void SceneActorReaction_ResolveDamage(void);

void SceneActorPlacement_PlayResponseAndResetState(void);

void SceneActorScript_OnCommand(void *actor, const u16 *command);

void SceneActorControl_RestoreInactiveDefaults(struct ChaseActor *);
void SceneActorPlacement_ShowActor(struct ChaseActor *, s32);
void SceneActorPlacement_ResumeResetControl(struct RoomActor *);
void SceneActorScript_ApplyRouteStartCommand(struct ChaseActor *, const u16 *);
void SceneActorScript_ApplyTargetResetCommand(struct ChaseActor *, const u8 *);
static void (*sGhostScriptCommands[])() = {
    SceneActorControl_RestoreInactiveDefaults,
    SceneActorPlacement_HideActor,
    SceneActorPlacement_ShowActor,
    SceneActorPlacement_ResumeResetControl,
    SceneActorScript_ApplyRouteStartCommand,
    SceneActorScript_ApplyTargetResetCommand,
    Ghost_CommandReleasePlayer,
    Ghost_RequestVisibility,
};

static inline u8 Ghost_GetAnimationIndex(struct ChaseActor *actor)
{
    return actor->base.animationIndex;
}

static inline u8 Ghost_GetAnimationRestart(struct ChaseActor *actor)
{
    return actor->base.restart;
}

static inline void Ghost_InitializeScriptFields(struct ChaseActor *actor)
{
    struct SceneActorBody *body = &actor->base.body;
    u32 id;
    struct ContactPosition origin;
    s32 first, second;
    s32 variant;
    actor->base.behaviorFlags = 0;
    actor->base.statusFlags = 0;
    actor->base.enabled = 0;
    actor->base.bounceTenths = 8;
    actor->base.placementFlags = MonsterInit_ReadKeywordHalfword('M', 0);
    ZeroFill8(&origin);
    id = Script_GetKeywordValue('N', 0);
    MonsterInit_ReadTargeting(&MonsterInit_ReadAttacks(actor)->base.tracking);
    if (Script_SeekToKeyword('l')) {
        first = MonsterInit_ReadWord(300);
        second = MonsterInit_ReadWord(300);
    } else {
        first = 0;
        second = 0;
    }
    if (Script_GetKeywordValue('b', 0))
        MonsterInit_SetStatusFlags(actor, 0x200);
    actor->base.findScript = MonsterInit_ReadKeywordHalfword('F', 0);
    actor->base.scriptId = MonsterInit_ReadKeywordHalfword('R', 0);
    if (Script_SeekToKeyword('A')) {
        MonsterInit_SetInitialHealth(actor, MonsterInit_ReadHalfword(0));
        actor->base.bodyPower = MonsterInit_ReadByte(0);
        actor->base.defense = MonsterInit_ReadByte(0);
        actor->base.contactReward = MonsterInit_ReadByte(0);
        actor->base.bodyAttributes = MonsterInit_ReadHalfword(0);
        actor->base.bodyWeakness = MonsterInit_ReadHalfword(0);
    }
    MonsterInit_InitializeHealth(actor, MonsterInit_GetInitialHealth(actor), first, second);
    if (Script_SeekToKeyword('X')) {
        actor->base.experience = MonsterInit_ReadWord(0);
        actor->base.fieldA1 = MonsterInit_ReadByte(0);
    }
    MonsterInit_WriteHalfword(&actor->base.hudKind, MonsterInit_ReadKeywordHalfword('K', 2));
    variant = (s16)Script_GetKeywordValue('V', -1);
    if (variant < 0)
        variant = 0xFFFF;
    MonsterInit_WriteHalfword(&actor->base.hudLabel, variant);
    if (Script_GetKeywordValue('H', 0))
        MonsterInit_SetStatusFlags(actor, 0x800);
    SceneBody_Init(body, id, &origin, 0, 4, actor);
    SceneBody_SetSprite(body, MonsterInit_GetDrawableKind(actor) ? 0 : actor->base.drawable);
    SceneBody_SetMovementProbe(body, ((struct Ghost *)actor)->base.movementProbe, 0x40, 0x40);
}

static inline void Ghost_InstallPrimaryCallbacks(struct ChaseActor *actor, void *cb274,
                                                 u32 (*cb260)(void *), void *cb224, void *cb228,
                                                 void *cb22C, void *control, void *cb230,
                                                 void *cb234, void *defaultReaction,
                                                 void *targetQuery, void *damage, void *contact)
{
    MonsterInit_SetBehaviorFlags(actor, 0x2000);
    actor->base.onUpdate = cb274;
    MonsterInit_WriteAnimationQuery(&actor->base.animationQuery.word, cb260);
    actor->base.onEntry = cb224;
    actor->base.onAlternateEntry = cb228;
    actor->base.onStanding = cb22C;
    actor->base.onReaction = cb230;
    actor->base.onDefeat = cb234;
    actor->base.onHidden = control;
    actor->base.defaultReaction = defaultReaction;
    MonsterInit_WriteCallback(&actor->base.contactQuery.opaque, 0);
    MonsterInit_WriteDataPointer(&actor->base.commandTable.opaque, 0);
    actor->base.routeReset = 0;
    actor->base.targetQuery = targetQuery;
    actor->base.sinkCallback = SceneActorReaction_SinkAndRemove;
    actor->base.onDamage = damage;
    actor->base.onContact = contact;
    actor->base.onLanding = 0;
    MonsterInit_ClearMotion(actor);
}

static inline void Ghost_InitializeCallbacks(struct ChaseActor *actor)
{
    Ghost_InitColliders(actor);
    Ghost_InstallPrimaryCallbacks(
        actor, Ghost_OnBehaviorUpdate, Ghost_GetMoveSpeed, Ghost_TurnTowardHeading,
        Ghost_UpdateDirectionalPose, Ghost_UpdateMovingPose, 0, Ghost_UpdateHitStagger,
        Ghost_UpdateDefeat, SceneActorReaction_OnEnemyDefault, 0, SceneActorReaction_ResolveDamage,
        SceneActorPlacement_PlayResponseAndResetState);
    actor->base.routeReset = Ghost_ResetMovementState;
    actor->base.reactionGate = Ghost_OnControlCleanup;
    MonsterInit_WriteCallback(&actor->base.contactQuery.opaque, Ghost_GetControlStatus);
    MonsterInit_WriteDataPointer(&actor->base.commandTable.opaque, sGhostScriptCommands);
    MonsterInit_SetMotionFlags(actor, 0x20);
    MonsterInit_SetBehaviorFlags(actor, 0x200);
    MonsterInit_SetStatusFlags(actor, 0x02100400);
    SceneActorBehavior_InitializeShadow(actor);
    SceneActorTerrain_ReadScriptParameters(actor);
    {
        u32 disabled = 0;
        if (MonsterInit_TestMotionFlags(actor, 4)) {
            MonsterInit_SetStatusFlags(actor, 0x2000);
            disabled = 1;
        }
        if (disabled != 1) {
            MonsterInit_SetState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, GHOST_ACTION_IDLE);
            SceneActorChase_SetControl(actor, MonsterInit_GetStandingControl(actor), 0);
        }
    }
    if (MonsterInit_TestMotionFlags(actor, 2))
        actor->base.regionId = gGameState->region;
    else
        actor->base.regionId = Region_FindContaining(&actor->base.body.position);
    if (MonsterInit_TestMotionFlags(actor, 0x40)) {
        struct ContactCollider *collider = &actor->base.colliderA;
        u32 mask = ~0x100;
        collider->flags = mask & collider->flags;
    }
}

static inline void Ghost_ReadPalette(struct ChaseActor *actor, u32 base, u32 alternate)
{
    s32 selected;
    actor->base.paletteOffset = MonsterInit_ReadKeywordHalfword('C', 0);
    actor->base.basePaletteBank = base;
    actor->base.paletteAlternateBank = alternate;
    actor->base.alternateOffset = MonsterInit_GetPaletteOffset(actor) + base;
    selected = MonsterInit_GetPaletteBase(actor) + MonsterInit_GetPaletteOffset(actor);
    if (!MonsterInit_GetDrawableKind(actor))
        AnimData_SelectPaletteBank(
            &((struct GhostVisual *)actor->base.drawable)->sequence.animation, selected);
    else
        ((struct SceneActorRegistryTileDrawable *)actor->base.drawable)->palette =
            gPaletteBankData + (selected << 5);
    if (MonsterInit_GetDrawableKind(actor) == 1)
        MonsterInit_SetWidgetScriptPalette(
            &((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile,
            SceneActorRegistry_GetTotalLinks());
    actor->base.alternatePalette = MonsterInit_GetPaletteBase(actor);
    actor->base.paletteBank = MonsterInit_GetPaletteBase(actor) + 2;
    actor->base.paletteTimer = 0x1EE;
}

static inline void Ghost_InstallCompletion(struct ChaseActor *actor)
{
    actor->base.onMessage = SceneActorScript_OnCommand;
    actor->base.update = (SceneActorResultCallback)Ghost_OnActorUpdate;
    actor->base.destroy = (SceneActorResultCallback)Ghost_Destroy;
}

static inline void Ghost_SelectAnimation(struct ChaseActor *actor, u32 selection, u32 variant,
                                         u32 flags)
{
    u32 force;
    if (flags & 0x10) {
        force = 0x10;
        flags &= ~0x10;
    } else
        force = 0;
    if (!actor->base.drawableKind) {
        struct SceneActorAnimationSequenceDrawable *drawable;
        actor->base.animationIndex = selection;
        drawable = (void *)actor->base.drawable;
        Anim_SetSequence(&drawable->sequence, (void *)drawable->resource, (u16)selection,
                         (u8)variant, (u8)flags);
    } else {
        struct AnimSprite *tile =
            &((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile;
        selection += variant;
        if (!force && Ghost_GetAnimationIndex(actor) == selection &&
            !Ghost_GetAnimationRestart(actor)) {
            if (flags == 1 && (tile->flags & 4))
                return;
            if (flags == 0 && !(tile->flags & 4))
                return;
        }
        SceneActorTurn_SetAnimationIndex(actor, selection);
        {
            u32 mode;
            if (flags & 4)
                mode = 6;
            else
                mode = 4;
            Anim_SetKeyframes(
                &((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile,
                actor->base.drawable, (u16)selection, 2, (u16)mode);
            if (flags & 1)
                tile->flags |= 4;
            else
                tile->flags &= ~4;
        }
    }
    actor->base.restart = 0;
}

static inline void Ghost_InitializeDrawable(struct ChaseActor *actor)
{
    struct ContactPosition position;
    if (!MonsterInit_GetDrawableKind(actor)) {
        u8 *d;
        actor->base.drawable = Heap_Alloc(0x5C);
        Memory_Clear(actor->base.drawable, 0x5C);
        d = MonsterInit_Drawable(actor);
        AnimData_Load(&((struct GhostVisual *)d)->sequence.animation, 0xD637);
        Sprite_Init(d, &((struct GhostVisual *)d)->sequence.animation, 0);
        SceneActorAnimation_InitEnemySequence(d, 0x29FB);
        if (actor->base.category == 0x11 || actor->base.category == 0x17)
            ((struct ActorSprite *)d)->priority = 1;
        actor->base.body.direction = 0;
    } else {
        u8 *d;
        void *res;
        actor->base.drawable = Heap_Alloc(0x80);
        Memory_Clear(actor->base.drawable, 0x80);
        d = MonsterInit_Drawable(actor);
        ZeroFill8(&position);
        res = ScriptProc_Start(0xCB05, 0xD637);
        *(struct DisplayResourceHeader *)d = *(struct DisplayResourceHeader *)res;
        ResourceHeader_Relocate(d, res);
        AnimSprite_InitLinked(&((struct SceneActorAnimationTileDrawable *)d)->tile, d, 0, 0, 2, 2,
                              0x3C, &position);
        actor->base.animationIndex = 0xFF;
    }
}

static inline u32 Ghost_ReadRoute(struct ChaseActor *actor, struct SceneActorRegistryRoute *route)
{
    struct ContactPosition point;
    route->activeBranch = 0;
    if (Script_SeekToKeyword('r')) {
        route->routeId = MonsterInit_ReadWord(0);
        route->parameterB = 0;
        route->pointId = MonsterInit_ReadWord(0);
        route->currentPoint = route->pointId;
        route->branches[MonsterInit_RouteActiveBranch(route)] = route->routeId;
        route->branches[MonsterInit_RouteAlternateBranch(route)] =
            Script_GetPc() ? Script_GetValue() : MonsterInit_RouteId(route);
        Path_GetPointPositionById((u16 *)&point, route->routeId, route->pointId);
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
        route->branches[MonsterInit_RouteActiveBranch(route)] = 0;
        route->branches[MonsterInit_RouteAlternateBranch(route)] = 0;
    }
    return 0;
}

s32 Ghost_Init(void *object)
{
    struct ChaseActor *actor = object;
    struct Ghost *ghost = object;
    u32 row, frameFlags;
    struct SceneActorRegistryRoute *route;
    struct SceneActorProfileEntry *profile;
    ghost->flags = 0;
    SceneActorRegistry_SetObjectContext(actor, actor, 0, 0);
    {
        u8 category = MONSTER_CATEGORY_GHOST;
        actor->base.category = category;
    }
    Ghost_InitActorProfile(actor);
    Ghost_InitializeDrawable(actor);
    Ghost_InitializeScriptFields(actor);
    route = (struct SceneActorRegistryRoute *)&ghost->route;
    if (Ghost_ReadRoute(actor, route)) {
        struct ContactPosition *dest = &actor->base.body.position;
        dest->x = MonsterInit_RoutePointXRaw(route);
        dest->z = MonsterInit_RoutePointZRaw(route);
        dest->y = MonsterInit_TerrainHeight(MonsterInit_CellIndex(dest), dest);
        MonsterInit_DrawablePosition(actor);
        actor->base.body.direction = Route_GetCurrentPointFacing(route);
    }
    if (Script_SeekToKeyword('p')) {
        actor->base.body.position.x = MonsterInit_ReadHalfword(0);
        actor->base.body.position.y = MonsterInit_ReadHalfword(0);
        actor->base.body.position.z = MonsterInit_ReadHalfword(0);
        actor->base.terrainCell = MonsterInit_CellIndex(&actor->base.body.position);
        actor->base.groundHeight =
            MonsterInit_TerrainHeight(actor->base.terrainCell, &actor->base.body.position);
        ghost->baseHeight = actor->base.groundHeight;
        MonsterInit_DrawablePosition(actor);
    } else
        ghost->baseHeight = actor->base.groundHeight;
    ghost->giveUpDelay = MonsterInit_ReadKeywordHalfword('l', 0);
    ghost->previousPlayerPosition = gPlayers[0]->body.position;
    if (Script_SeekToKeyword('P')) {
        ghost->drainInterval = MonsterInit_ReadByte(0);
        ghost->drainDuration = MonsterInit_ReadByte(0);
        ghost->particleStyle = MonsterInit_ReadByte(0);
    }
    if (Script_GetKeywordValue('g', 0))
        Ghost_SetFlags(ghost, GHOST_FLAG_WORLD_FLAG_LIGHT);
    if (Script_SeekToKeyword('d')) {
        ghost->talkScript = MonsterInit_ReadHalfword(0);
        MonsterInit_ReadScriptWord(&ghost->talkRangeSquared, 0);
        ghost->talkRangeSquared *= ghost->talkRangeSquared;
    } else {
        ghost->talkScript = 0;
        ghost->talkRangeSquared = 0;
    }
    if (Script_GetKeywordValue('i', 0))
        Ghost_SetFlags(ghost, GHOST_FLAG_ALWAYS_HIDDEN);
    Ghost_ReadPalette(actor, 0x1EB, 0x192);
    if (!Script_GetKeywordValue('U', 0)) {
        struct Ghost *context = actor->base.context;
        s32 enabled;
        if (Ghost_TestFlags(context, GHOST_FLAG_WORLD_FLAG_LIGHT))
            enabled = MonsterInit_TestWorldFlags(0x20);
        else
            enabled = gGameState->sunLevel;
        if (enabled > 0) {
            Ghost_SetFlags(context, GHOST_FLAG_VANISHING);
            ((struct ActorSprite *)actor->base.drawable)->flags |= 1;
            context->visibilityTimer = 0;
        } else {
            Ghost_SetFlags(context, GHOST_FLAG_APPEARING);
            ((struct ActorSprite *)actor->base.drawable)->flags &= ~1;
            context->visibilityTimer = 0;
        }
    }
    Ghost_InitializeCallbacks(actor);
    if (Script_GetKeywordValue('S', 0) || !MonsterInit_IsInCurrentRegion(actor))
        SceneActorPlacement_HideActor(actor, 0);
    SceneActorAnimation_SelectDirectionalEntry(&actor->base, GHOST_ANIM_STAND);
    if (!MonsterInit_GetDrawableKind(actor))
        DisplaySequence_Step(actor->base.drawable);
    else
        Anim_Step(&((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile,
                  actor->base.drawable);
    MonsterInit_InitializeReceiver(actor);
    SceneActorBehavior_InstallCallbackTables(actor);
    Ghost_InstallActionTable(actor);
    Ghost_InstallBehaviorTable(actor);
    Ghost_InstallAlertTable(actor);
    if (ghost->talkScript) {
        Ghost_InstallScriptedTable(actor);
        MonsterInit_SetStatusFlags(actor, 8);
    }
    profile = SceneActorProfiles_GetEntryAddress(actor->base.profileId, actor->base.profileMode, GHOST_ANIM_FLY);
    Ghost_GetDirectionalFrame(actor->base.body.direction, &row, &frameFlags);
    Ghost_SelectAnimation(actor, profile->value, row, frameFlags);
    actor->base.bounceTenths = 2;
    Ghost_InitAfterimages(actor);
    MonsterInit_SaveControl(MonsterInit_SavedControlOf(actor), actor);
    actor->base.saved.privateFlags = ghost->flags;
    Ghost_InstallCompletion(actor);
    if (!SceneActorRegistry_LinkActor(actor))
        return -1;
    return 0;
}

void Ghost_Create(void)
{
    void *block = Heap_Alloc(sizeof(struct Ghost));
    if (block != 0) {
        Memory_Clear(block, sizeof(struct Ghost));
        if (Ghost_Init(block) < 0) {
            Ghost_Destroy(block);
            Heap_Free(block);
        }
    }
}
