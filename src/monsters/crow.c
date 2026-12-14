#include "scene/motion/scene_actor_displacement.h"
#include "scene/collision/contact_actor.h"
#include "monsters/crow.h"
#include "global.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "scene/actor/scene_actor_registry.h"
#include "npc/manager/scene_actor_animation.h"
#include "scene/motion/scene_actor_chase_reaction.h"
#include "scene/motion/scene_actor_turn.h"
#include "scene/actor/scene_actor_behavior.h"
#include "script/script_utility.h"
#include "engine/ram.h"
#include "player/player.h"
#include "scene/actor/scene_actor_reset.h"
#include "scene/motion/scene_actor_terrain.h"
#include "scene/actor/scene_actor_control_motion.h"
#include "engine/video/display_sequence_inline.h"
#include "engine/video/display_animation.h"
#include "scene/actor/scene_actor_script.h"
#include "engine/engine.h"
#include "scene/motion/scene_actor_route.h"
#include "scene/actor/scene_actor_state.h"
#include "scene/collision/scene_body_api.h"
#include "engine/video/render.h"
#include "engine/engine_globals.h"
#include "monsters/scene_actor_init_group.h"
#include "monsters/scene_actor_init_graphics.h"
#include "scene/actor/scene_actor_init_dispatch.h"
#include "engine/math/math_shift.h"
#include "scene/actor/scene_actor_placement.h"
#include "scene/collision/scene_actor_contact_response.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/motion/scene_actor_chase.h"
#include "engine/math/monster_particle_random.h"

/* Records type-one contacts reported by the Crow attack collider. */

void Crow_OnAttackContact(u8 *unused, struct ContactCollider *obj, struct ChaseActor *actor)
{
    int mask;
    u32 *flags;
    if (obj->contactFlags != 1)
        return;
    if ((SceneActor_ActionsBlocked(actor) == 0) && (obj->contactFlags & 0xF)) {
        actor->base.spottedObjectId = obj->collisionId;
        flags = &actor->base.statusFlags;
        mask = 0xFEFFFFFF;
        *flags &= mask;
    }
}

void SceneActorBehavior_ApplyContactReaction(struct SceneActorBehaviorContactView *,
                                             struct SceneActorBehaviorContactView *,
                                             struct RoomActor *);

void Crow_OnBodyContact(struct SceneActorBehaviorContactView *source,
                        struct SceneActorBehaviorContactView *destination, struct ChaseActor *actor)
{
    s32 power;
    u32 sample;
    if (SceneActor_ActionsBlocked(actor)) {
        return;
    }
    if (SceneActor_MaskedHalfword(0x800, &source->flags))
        return;
    SceneActorBehavior_ApplyContactReaction(source, destination, (void *)actor);
    sample = ParticleRandom_ReadDirectSample((const u16 *)RANDOM_TABLE_ADDR);
    power = destination->power - (sample & 15);
    destination->power = power < 20 ? 20 : power;
}

void Crow_PlayFlightAnimation(struct ChaseActor *actor)
{
    SceneActorControl_TakeFlag(&actor->base.controlEntered);
    SceneActorAnimation_SelectDirectionalEntry(actor, CROW_ANIMATION_FLY);
    Crow_PlayAnimationCue(actor);
}

s32 Mod(s32, s32);

static inline u8 Crow_TestFlags(struct Crow *crow, u32 mask)
{
    if (crow->flags & mask)
        return 1;
    return 0;
}

/* Stands; unless waiting for a script, pecks every 90 frames, which keeps it on the ground 40
 * frames longer. */
void Crow_PlayStandingAnimation(struct ChaseActor *actor, s32 tick)
{
    struct Crow *crow = actor->base.context;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, CROW_ANIMATION_STAND);
    } else if (!Crow_TestFlags(crow, CROW_FLAG_WAIT_FOR_SCRIPT)) {
        if (!Mod(tick, 90)) {
            SceneActorAnimation_SelectDirectionalEntry(&actor->base, CROW_ANIMATION_PECK);
            crow->groundWaitTime += 40;
        } else if (actor->base.restart) {
            SceneActorAnimation_SelectDirectionalEntry(&actor->base, CROW_ANIMATION_STAND);
        }
    }
}

/* The take-off: the jump, then four wing beats (each with the wing sound), then the step is
 * done (Crow_TakeOff moves on to the dive). Crow_UpdateHeight lifts the crow meanwhile. */
void Crow_PlayTakeOffAnimation(struct ChaseActor *actor)
{
    struct Crow *crow = actor->base.context;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        SceneActorAnimation_SelectDirectionalEntry((void *)actor, CROW_ANIMATION_TAKE_OFF);
        crow->takeOffFlaps = 0;
    }
    if (crow->takeOffFlaps)
        Crow_PlayAnimationCue((u8 *)actor);
    if (actor->base.restart) {
        switch (crow->takeOffFlaps) {
            case 0:
            case 1:
            case 2:
            case 3:
                SceneActorAnimation_SelectDirectionalEntry((void *)actor, CROW_ANIMATION_FLAP);
                break;
            case 5:
                actor->base.stepDone = 1;
                return;
        }
        crow->takeOffFlaps++;
    }
}

void Crow_PlayTurnAnimation(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered))
        SceneActorTurn_SelectProfileAnimation((void *)actor, CROW_ANIMATION_TURN, 0, 0);
}

static inline void Crow_SelectAnimation(struct RoomActor *actor, u32 selection, u32 variant,
                                        u32 flags)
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

void Crow_PlayDiveAnimation(struct ChaseActor *actor)
{
    struct SceneActorProfileEntry *entry;
    struct SceneActorBody *body;
    s32 variant, flags;
    if (!SceneActorControl_TakeFlag(&actor->base.controlEntered))
        return;
    body = &actor->base.body;
    entry = SceneActorProfiles_GetEntryAddress(actor->base.profileId, actor->base.profileMode,
                                               CROW_ANIMATION_TURN);
    Crow_GetDirectionalFrameAndFlip(body->direction, &variant, &flags);
    Crow_SelectAnimation(&actor->base, entry->value, variant, flags);
}

void Crow_PlayRiseAnimation(struct ChaseActor *actor)
{
    SceneActorControl_TakeFlag(&actor->base.controlEntered);
    SceneActorAnimation_SelectDirectionalEntry(actor, CROW_ANIMATION_FLAP);
}

/* The hit reaction (onReaction, from the shared reaction code): the hit animation while the
 * knockback displacement plays out (at least 30 frames), then 10 more frames of hit immunity,
 * the attack collider back on, and circling again (low confidence: no hit was measured). */
void Crow_RecoverFromDisplacement(struct ChaseActor *actor, s32 elapsed)
{
    struct Crow *crow = actor->base.context;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        u32 mask = 0x20;
        mask |= actor->base.motionFlags;
        actor->base.motionFlags = mask;
        SceneActorAnimation_SelectDirectionalEntry((void *)actor, CROW_ANIMATION_HIT);
    }
    MonsterInit_SetStatusFlags(actor, 0x100000);
    if (elapsed < 20) {
        u32 mask = 0x20;
        mask |= actor->base.reactionFlags;
        actor->base.reactionFlags = mask;
    }
    if (SceneActorDisplacement_Step(&actor->base) && elapsed > 30) {
        actor->base.colliderA.responseValue += 10;
        actor->base.stepDone = 1;
        {
            u16 *motionFlags = &actor->base.motionFlags;
            u32 mask = ~0x20;
            ((struct SceneActorReactionMotionFlags *)motionFlags)->bits &= mask;
        }
        SceneActorChase_ClearWordFlags(&actor->base.behaviorFlags, 0x80);
        crow->bobPhase = 0;
        Crow_EnableAttackCollider(actor);
        actor->base.body.direction = actor->base.tracking.heading;
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, CROW_ACTION_CIRCLE);
        actor->base.body.direction = actor->base.tracking.heading;
        actor->base.animationDurationScale = 64;
    }
}

/* The defeat (onDefeat): the defeat animation with the body collider off, a 30-frame blink,
 * then the defeat script, the Monster Book entry, the item drop, and withdrawal (state 1,
 * behavior 2 hides the actor). */

void *Bestiary_GetEntryForActor(u32, u32);

void Bestiary_UnlockEntry(void *);

void SceneActorBehavior_CallDropScript(struct RoomActor *);

void SceneActorPlacement_PlayCategoryEventSound(struct ChaseActor *);

u8 Sprite_BlinkUntilExpired(void *, s32, s32, s32);

void Crow_UpdateDefeat(struct ChaseActor *actor, s32 frame)
{
    s32 values[8];
    struct ScriptUtilityArguments arguments;
    u16 script;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        SceneActorAnimation_SelectDirectionalEntry((void *)actor, CROW_ANIMATION_DEFEAT);
        SceneActorPlacement_PlayCategoryEventSound(actor);
        actor->base.colliderA.flags |= CONTACT_COLLIDER_DISABLED;
    }
    if (!Sprite_BlinkUntilExpired(actor->base.drawable, frame, 10, 30))
        return;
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
    if (!SceneActorChase_QueryMotionFlagComponent(actor, 0x4000) &&
        (u32)(actor->base.category - 11) > 2)
        Bestiary_UnlockEntry(
            Bestiary_GetEntryForActor(actor->base.category, actor->base.paletteOffset));
    if (!Flags_MaskedWord(0x400, &actor->base.behaviorFlags))
        SceneActorBehavior_CallDropScript((void *)actor);
    actor->base.attachmentTimer = 0;
    SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
    SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_WITHDRAWN, 0, SCENE_ACTOR_WITHDRAWN_HIDE_OFFSCREEN);
    ActorShadow_Disable(actor->base.shadow);
}


extern s16 gSineTable[];

static inline u32 Crow_NextHopRandom(const u16 *table)
{
    u32 i = (gRandomIndex + 1) & 1023;
    gRandomIndex = i;
    i *= 2;
    return *(const u16 *)((u32)table + i);
}

static inline s32 Crow_ScaleFixed12(s32 n)
{
    if (n >= 0)
        return n >> 12;
    return -((-n) >> 12);
}

static inline void Crow_MakeHopVelocity(struct ContactPosition *out, u32 angle, s32 speed)
{
    out->x = Crow_ScaleFixed12(gSineTable[(angle + 64) & 255] * speed);
    out->y = 0;
    out->z = Crow_ScaleFixed12(gSineTable[angle & 255] * speed);
}

static inline void Crow_AddHopPosition(struct ContactPosition *out, const struct ContactPosition *a,
                                       const struct ContactPosition *b)
{
    out->x = b->x + a->x;
    out->y = b->y + a->y;
    out->z = b->z + a->z;
}

static inline void Crow_GetCellCenter(struct ContactPosition *p, s32 cell)
{
    s32 x = Mod(cell, ((struct SceneActorChaseTerrainGrid *)gTerrainMap->cells)->width);
    s32 z = Div(cell, ((struct SceneActorChaseTerrainGrid *)gTerrainMap->cells)->width);
    struct SceneActorChaseTerrainOverride *override;
    struct SceneActorChaseTerrainCell *data;
    p->x = (x << 8) + 128;
    override = (void *)TerrainModifiers_FindCellOverride(cell, 1);
    if (override)
        data = &override->properties;
    else
        data = &((struct SceneActorChaseTerrainGrid *)gTerrainMap->cells)->cells[cell];
    p->y = (data->attributes & 15) << 8;
    p->z = (z << 8) + 128;
}

static inline u8 Crow_TakeHopEntry(struct ChaseActor *actor, u8 **saved)
{
    u8 *field = &actor->base.stateEntered;
    u32 value = *field;
    *saved = field;
    if (value) {
        *field = 0;
        return 1;
    }
    return 0;
}

/* Action 2: one hop in a random direction (speed 1-8, up 14, gravity 2 a frame) that stops
 * moving sideways at the edge of the home cell; on landing, back to action 0. */

void Crow_HopWithinHomeCell(struct ChaseActor *actor)
{
    struct Crow *state = actor->base.context;
    struct ContactPosition home, next;
    s32 ground = SceneActorChase_HeightAt(actor->base.terrainCell, &actor->base.body.position);
    u8 *stateEntered;
    s32 cell;
    if (Crow_TakeHopEntry(actor, &stateEntered)) {
        u32 angle;
        SceneActorChase_SetControl(actor, actor->base.onStanding, CROW_CONTROL_STAND);
        Crow_GetCellCenter(&home, state->homeCell);
        actor->base.body.direction = angle = Crow_NextHopRandom(gRandomTable) & 255;
        ZeroFill8(&state->velocity);
        Crow_MakeHopVelocity(&state->velocity, angle, (Crow_NextHopRandom(gRandomTable) & 7) + 1);
        state->velocity.y = 14;
    }
    if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque))
        return;
    Crow_AddHopPosition(&next, &actor->base.body.position, &state->velocity);
    cell = SceneActorChase_CellAt(&next);
    if (state->homeCell != cell) {
        state->velocity.x = 0;
        state->velocity.z = 0;
    }
    actor->base.body.motion.x += state->velocity.x;
    actor->base.body.motion.z += state->velocity.z;
    actor->base.heightOffset += state->velocity.y;
    state->velocity.y -= 2;
    if (ground >= (s16)actor->base.heightOffset) {
        actor->base.body.position.y = ground;
        actor->base.heightOffset = ground;
        ZeroFill8(&state->velocity);
        actor->base.state = SCENE_ACTOR_STATE_ACTIVE;
        actor->base.phase = 0;
        actor->base.behavior = CROW_ACTION_WAIT_ON_GROUND;
        actor->base.stateTimer = 0;
        *stateEntered = 1;
    } else
        actor->base.stateTimer++;
}

static inline s32 Crow_NormalizeHeading(s32 n)
{
    if (n > 128)
        n -= 256;
    else if (n < -128)
        n += 256;
    return n;
}

static inline s32 Crow_HeadingMagnitude(s32 n)
{
    if (n < 0)
        n = -n;
    return n;
}

static inline void Crow_MakeSteeringVelocity(struct ContactPosition *out, u32 angle, s32 speed)
{
    out->x = Math_ShiftTowardZero(gSineTable[(angle + 64) & 255] * speed, 12);
    out->y = 0;
    out->z = Math_ShiftTowardZero(gSineTable[angle & 255] * speed, 12);
}

static inline s32 Crow_ClampTurnSpeed(s32 n, s32 min, s32 *out)
{
    *out = n;
    n = n > 0 ? n : min;
    return n;
}

/* Action 1, circling flight. The sprite is drawn rotated to the heading (affine) while it
 * runs. Each frame the crow flies ahead at speed and, every turnDelay frames, turns by step
 * toward a goal heading:
 *   after circleTime frames: toward the player (step a quarter of the error, 4-8); once within
 *     11 of it, rise and dive (behavior 0); after 20 steps without lining up, fly straight;
 *   the player very close (squared distance under 0x7D00): fly straight;
 *   inside circleRange: sideways to the player (step speed / 8, 2-6), circling;
 *   farther: toward the player (step an eighth of the error, 2-6); within 31, fly straight.
 * Measured: entered after every straight flight and climb; left for FLY_STRAIGHT. */
void Crow_SteerAroundPlayer(struct ChaseActor *actor)
{
    struct Crow *crow = actor->base.context;
    struct ContactPosition delta;
    struct ContactPosition velocity;
    s32 angle;
    s32 turn;
    s32 step;
    s16 dx;
    s16 dz;
    u8 *speed;
    struct ContactPosition *out;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        struct SceneActorAnimationSequenceDrawable *drawable = actor->base.drawable;
        drawable->sprite.flags |= DISPLAY_SPRITE_AFFINE;
        SceneActorChase_SetControl(actor, actor->base.onEntry, CROW_CONTROL_TURN);
    }
    if (crow->circleTime < ((s32)actor->base.stateTimer)) {
        Chase_Delta(&delta, &actor->base.body.position, (void *)&gPlayers[0]->body.position);
        dx = delta.x;
        dz = delta.z;
        angle = Math_Atan2(dx, dz);
        turn = Crow_NormalizeHeading(angle - actor->base.body.direction);
        if (turn < 0)
            turn = -turn;
        if (turn <= 11) {
            struct SceneActorAnimationSequenceDrawable *drawable;
            crow->lineUpTurns = 0;
            drawable = actor->base.drawable;
            drawable->sprite.flags &= ~DISPLAY_SPRITE_AFFINE;
            SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 2, CROW_BEHAVIOR_RISE_BEFORE_DIVE);
            return;
        }
        step = Crow_ClampTurnSpeed(Math_ShiftTowardZero(turn, 2), 4, &step);
        if (step > 8)
            step = 8;
        if (crow->lineUpTurns > 20) {
            crow->lineUpTurns = 0;
            crow->turnDelay = 0;
            SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, CROW_ACTION_FLY_STRAIGHT);
            return;
        } else {
            crow->lineUpTurns++;
            crow->turnDelay = 0;
        }
    } else if (actor->base.tracking.distance <= 0x7CFF) {
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, CROW_ACTION_FLY_STRAIGHT);
        return;
    } else if (crow->circleRange > actor->base.tracking.distance) {
        Chase_Delta(&delta, (void *)&gPlayers[0]->body.position, &actor->base.body.position);
        angle = Math_Atan2(delta.x, delta.z);
        turn = Crow_HeadingMagnitude(
            Crow_NormalizeHeading(((angle + 64) & 255) - actor->base.body.direction));
        if (turn <= 63)
            angle += 64;
        else
            angle += 192;
        angle &= 255;
        step = Div(crow->speed, 8);
        if (step <= 0)
            step = 2;
        goto clamp;
    } else {
        Chase_Delta(&delta, &actor->base.body.position, (void *)&gPlayers[0]->body.position);
        angle = Math_Atan2(delta.x, delta.z);
        turn = Crow_NormalizeHeading(angle - actor->base.body.direction);
        if (turn < 0)
            turn = -turn;
        if (turn <= 31) {
            SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, CROW_ACTION_FLY_STRAIGHT);
            return;
        }
        step = Crow_ClampTurnSpeed(Math_ShiftTowardZero(turn, 3), 2, &step);
    clamp:
        if (step > 6)
            step = 6;
    }
    speed = &crow->speed;
    out = &velocity;
    Crow_MakeSteeringVelocity(out, actor->base.body.direction, *speed);
    actor->base.body.motion = velocity;
    if (!crow->turnDelay) {
        if ((Crow_NormalizeHeading(angle - actor->base.body.direction)) > 0)
            actor->base.body.direction += step;
        else
            actor->base.body.direction -= step;
        ((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sprite.attribute =
            0x9F - actor->base.body.direction;
        if (actor->base.paletteOffset == 0)
            crow->turnDelay = 4;
        else
            crow->turnDelay = 2;
    }
    if (crow->turnDelay)
        crow->turnDelay--;
    actor->base.stateTimer++;
}

static inline u32 Crow_NextWanderRandom(void)
{
    u32 *indexPtr = &gRandomIndex;
    u32 i = (*indexPtr + 1) & 1023;
    *indexPtr = i;
    i *= 2;
    {
        u32 tab = RANDOM_TABLE_ADDR;
        return *(const u16 *)(i + tab);
    }
}

/* Action 0: stands (Crow_PlayStandingAnimation pecks) for 20-147 frames, then hops. Each frame
 * it looks for the player (contactQuery, Crow_TryNoticePlayer); while CROW_FLAG_WAIT_FOR_SCRIPT
 * it does neither. Measured: 15-frame hops between waits of 40-180 frames. */
void Crow_WaitOnGround(struct ChaseActor *actor)
{
    struct Crow *crow = actor->base.context;
    if (SceneActorControl_TakeStateEntry(actor)) {
        SceneActorChase_SetControl(actor, actor->base.onStanding, CROW_CONTROL_STAND);
        crow->groundWaitTime = (Crow_NextWanderRandom() & 0x7F) + 0x14;
    }
    if (!SceneActorPlacement_TestValue(CROW_FLAG_WAIT_FOR_SCRIPT, crow->flags)) {
        u8 noticed = Callback_InvokeActor(actor, actor->base.contactQuery.opaque);
        if (!noticed) {
            if ((s32)actor->base.stateTimer > crow->groundWaitTime && actor->base.restart) {
                SceneActorChase_SetBehavior(actor, CROW_ACTION_HOP);
            } else {
                actor->base.stateTimer++;
            }
        }
    }
}

/* Action 3: the take-off animation (it lifts the crow), then the dive. Measured: 119 frames,
 * the crow 281 higher, then behavior 1. */
void Crow_TakeOff(struct ChaseActor *actor)
{
    if (Chase_TakeArrived(actor)) {
        SceneActorChase_SetControl(actor, Crow_PlayTakeOffAnimation, CROW_CONTROL_TAKE_OFF);
    }
    Callback_InvokeActor(actor, actor->base.contactQuery.opaque);
    if (actor->base.stepDone) {
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 2, CROW_BEHAVIOR_DIVE);
    } else {
        actor->base.stateTimer++;
    }
}

/* Action 4: flies straight ahead at speed for 24 frames (variant 1) or 40; then, inside
 * circleRange or with the player more than an eighth of a turn off the heading, circles again.
 * Measured: 25-26 frames, then action 1. */
void Crow_FlyStraight(struct ChaseActor *actor)
{
    struct Crow *crow = actor->base.context;
    struct ContactPosition delta, velocity;
    s32 limit;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        struct SceneActorAnimationSequenceDrawable *drawable = actor->base.drawable;
        drawable->sprite.flags &= ~DISPLAY_SPRITE_AFFINE;
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, CROW_CONTROL_FLY);
    }
    limit = actor->base.paletteOffset == 1 ? 0x18 : 0x28;
    if ((s32)actor->base.stateTimer > limit) {
        if (crow->circleRange > actor->base.tracking.distance) {
            SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, CROW_ACTION_CIRCLE);
            return;
        }
        Chase_Delta(&delta, &actor->base.body.position, (void *)&gPlayers[0]->body.position);
        if (Crow_HeadingMagnitude(Crow_NormalizeHeading(Math_Atan2(delta.x, delta.z) -
                                                        actor->base.body.direction)) > 0x40) {
            SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, CROW_ACTION_CIRCLE);
            return;
        }
    }
    Crow_MakeSteeringVelocity(&velocity, actor->base.body.direction, crow->speed);
    actor->base.body.motion = velocity;
    actor->base.stateTimer++;
}

static void *sCrowActionHandlers[] = {
    Crow_WaitOnGround, Crow_SteerAroundPlayer, Crow_HopWithinHomeCell,
    Crow_TakeOff,      Crow_FlyStraight,
};

void Crow_InstallActionTable(struct ChaseActor *actor)
{
    actor->base.actionCallbacks = sCrowActionHandlers;
}

/* Script command 6: take off now (also from CROW_FLAG_WAIT_FOR_SCRIPT) with the player found
 * (tracking flag 8) and status 0x100000 (flying). */
void Crow_ScriptTakeOff(struct ChaseActor *actor)
{
    if (!SceneActor_ActionsBlocked(actor) && gPlayers[0]) {
        struct Crow *crow = actor->base.context;
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0x10);
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, CROW_ACTION_TAKE_OFF);
        SceneActorChase_ClearWordFlags(&crow->flags, CROW_FLAG_WAIT_FOR_SCRIPT);
        {
            struct SceneActorChaseTracking *tracking = &actor->base.tracking;
            u32 mask = 8;
            mask |= tracking->flags;
            tracking->flags = mask;
        }
        MonsterInit_SetStatusFlags(actor, 0x100000);
    }
}

/* routeReset: back to the keyword 'p' position on the ground, standing, every Crow member
 * cleared (RoomActor.routeReset, called by SceneActorRegistry_RestoreActorDefaults). */

void Crow_ResetGroundState(struct ChaseActor *actor)
{
    struct Crow *crow = actor->base.context;
    crow->takeOffFlaps = 0;
    crow->field3EE = 0;
    crow->field3EF = 0;
    crow->turnDelay = 0;
    crow->lineUpTurns = 0;
    crow->flags = 0;
    actor->base.body.position = crow->storedPosition;
    actor->base.terrainCell = crow->homeCell;
    actor->base.groundHeight =
        SceneActorTerrain_GetHeight(actor->base.terrainCell, &crow->storedPosition);
    actor->base.heightOffset = actor->base.body.position.y;
    actor->base.body.position.y = actor->base.groundHeight;
    MonsterInit_DrawablePosition(actor);
    ZeroFill8(&crow->curveStart);
    ZeroFill8(&crow->curveEnd);
    ZeroFill8(&crow->velocity);
    SceneActorAnimation_SelectDirectionalEntry((void *)actor, CROW_ANIMATION_STAND);
    DisplaySequence_Step(actor->base.drawable);
}

/* Before the state callback: places the crow at heightOffset. On the ground, diving and rising
 * that is all. Flying (status 0x100000): during the take-off it rises along a sine until it
 * is CROW_FLIGHT_HEIGHT above the ground; otherwise it corrects 2 a frame toward that height
 * when more than 16 off, and while flying or turning (controls 1 and 2) its sprite bobs with
 * the wing beat. */
void Crow_UpdateHeight(struct ChaseActor *actor)
{
    struct Crow *crow = actor->base.context;
    if (SceneActor_ActionsBlocked(actor))
        return;
    if (actor->base.controlKind == CROW_CONTROL_STAND || actor->base.controlKind == CROW_CONTROL_DIVE ||
        actor->base.controlKind == CROW_CONTROL_RISE) {
        actor->base.body.position.y = actor->base.heightOffset;
        return;
    }
    if (Flags_MaskedWord(0x100000, &actor->base.statusFlags)) {
        if (actor->base.controlKind != CROW_CONTROL_TAKE_OFF)
            goto adjust;
        {
            s32 height = (SceneActorTerrain_GetCell(
                              (SceneActorTerrain_GetCellIndex(&actor->base.body.position)))
                              ->shapeAndHeight &
                          15)
                         << 8;
            if ((s16)actor->base.heightOffset < height + CROW_FLIGHT_HEIGHT) {
                actor->base.heightOffset += Crow_ScaleFixed12(gSineTable[crow->bobPhase] * 8);
                if (crow->bobPhase <= 0x3F)
                    crow->bobPhase++;
            }
        }
    }
    actor->base.body.position.y = actor->base.heightOffset;
    return;
adjust: {
    s32 diff;
    s32 magnitude;
    s32 bias;
    bias = -CROW_FLIGHT_HEIGHT;
    diff = actor->base.groundHeight - (actor->base.body.position.y + bias);
    magnitude = diff;
    if (magnitude < 0)
        magnitude = -magnitude;
    if (magnitude > 0x10) {
        if (diff < 0)
            actor->base.heightOffset -= 2;
        else
            actor->base.heightOffset += 2;
    }
}
    actor->base.body.position.y = actor->base.heightOffset;
    if ((u8)(actor->base.controlKind - 1) <= 1) {
        struct DisplaySequenceState *sequence;
        struct SceneActorAnimationSequenceDrawable *drawable;
        drawable = actor->base.drawable;
        sequence = &drawable->sequence;
        switch (sequence->index) {
            case 0:
                *(u16 *)&drawable->sprite.position.y = *(u16 *)&drawable->sprite.position.y + 0x18;
                break;
            case 1: {
                u32 base = *(u16 *)&drawable->sprite.position.y + 0x18;
                *(u16 *)&drawable->sprite.position.y = base + (sequence->elapsed << 2);
                break;
            }
            case 2: {
                u32 base = *(u16 *)&drawable->sprite.position.y + 0x3E;
                *(u16 *)&drawable->sprite.position.y = base - sequence->elapsed * 12;
                break;
            }
            case 3: {
                u32 base = *(u16 *)&drawable->sprite.position.y + 2;
                *(u16 *)&drawable->sprite.position.y = base - (sequence->elapsed << 3);
                break;
            }
            case 4: {
                u32 base = *(u16 *)&drawable->sprite.position.y - 0x16;
                *(u16 *)&drawable->sprite.position.y = base + sequence->elapsed * 7;
                break;
            }
        }
    }
    return;
}

void SceneActorCollision_InitBody(u8 *, struct ContactPackedVector *, struct ContactPackedVector *,
                                  void (*)(void), u8 *);

void SceneActorCollision_InitAttack(u8 *, struct ContactPackedVector *,
                                    struct ContactPackedVector *, void (*)(void), u32, u8 *);

/* Body collider 0x2A x 0x80 x 0x2A; attack collider 0x10 x 0x5C x 0x10 with attack record 0. */
void Crow_InitColliders(u8 *actor)
{
    struct ContactPackedVector bodySize, bodyOffset, attackSize, attackOffset;
    bodySize.x = 0x2a;
    bodySize.y = 0x80;
    bodySize.z = 0x2a;
    bodyOffset.x = 0;
    bodyOffset.y = 0;
    bodyOffset.z = 0;
    SceneActorCollision_InitBody(actor, &bodySize, &bodyOffset, Crow_OnBodyContact, actor);
    attackSize.x = 0x10;
    attackSize.y = 0x5c;
    attackSize.z = 0x10;
    attackOffset.x = 0;
    attackOffset.y = 0;
    attackOffset.z = 0;
    SceneActorCollision_InitAttack(actor, &attackSize, &attackOffset, Crow_OnAttackContact, 0, actor);
}

static u32 sCrowRouteSpeeds[] = {0x4, 0x6, 0x8, 0xA};

/* animationQuery: the speed along a route, rising with the frames in the state (under 30,
 * under 50, under 70, more). */
u32 Crow_GetRouteSpeed(struct ChaseActor *actor)
{
    s32 frames = (s32)actor->base.stateTimer;
    s32 i = 0;
    if (frames > 0x1d) {
        i = 1;
        if (frames > 0x31) {
            i = 3;
            if (frames <= 0x45)
                i = 2;
        }
    }
    return sCrowRouteSpeeds[i];
}

void Crow_InitProfile(struct ChaseActor *actor)
{
    actor->base.profileId = SceneActorProfiles_FindOrAdd(MONSTER_CATEGORY_CROW, 0);
}

/* Back to flying after a hit (status 0x100000) with the attack collider on. */
void Crow_EnableAttackCollider(struct ChaseActor *actor)
{
    struct Crow *crow = actor->base.context;
    MonsterInit_SetStatusFlags(actor, 0x100000);
    SceneActorChase_ClearWordFlags(&crow->flags, CROW_FLAG_UNUSED_1);
    actor->base.colliderB.flags &= ~CONTACT_COLLIDER_DISABLED;
}

/* The heading's eighth of a turn as one of five frames (0 facing +x .. 4), the other three
 * mirrored (flags 1). */
void Crow_GetDirectionalFrameAndFlip(u16 heading, s32 *variant, s32 *flags)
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

static inline s32 Crow_GetCollisionHeight(s32 cell, struct ContactPosition *p)
{
    u32 attr = SceneActorTerrain_GetCell(cell)->shapeAndHeight;
    u32 kind = attr >> 4;
    u32 mask = 15;
    s32 height;
    mask &= attr;
    height = mask << 8;
    switch (kind) {
        case 1:
            height -= *(u8 *)&p->z;
            break;
        case 2:
            height -= *(u8 *)&p->x;
            break;
    }
    return height;
}

static inline void Crow_AddMotion(struct ContactPosition *p, struct ContactPosition *a)
{
    p->x = a->x + p->x;
    p->y = a->y + p->y;
    p->z = a->z + p->z;
}

static inline void Crow_ClearFlags(struct Crow *crow, u32 mask)
{
    crow->flags &= ~mask;
}

static inline void Crow_SetFlags(struct Crow *crow, u32 mask)
{
    crow->flags |= mask;
}

/* After the control, while diving: if the next position is in a cell higher than the crow, all
 * motion stops and CROW_FLAG_BLOCKED makes the dive pull up; below the ground there, the
 * vertical motion stops. */
void Crow_StopAtRaisedTerrain(struct ChaseActor *actor)
{
    struct Crow *crow = actor->base.context;
    struct ContactPosition target;
    Crow_ClearFlags(crow, CROW_FLAG_BLOCKED);
    if (actor->base.controlKind == CROW_CONTROL_DIVE) {
        struct ContactPosition *next = &target;
        struct ContactPosition *position = &actor->base.body.position;
        struct ContactPosition *offset = &actor->base.secondaryMotion;

        s32 height;

        next->x = offset->x + position->x;
        next->y = offset->y + position->y;
        next->z = offset->z + position->z;
        Crow_AddMotion(next, &actor->base.body.motion);
        height = Crow_GetCollisionHeight(SceneActorTerrain_GetCellIndex(&target), &target);
        if (actor->base.groundHeight + (s16)actor->base.heightOffset < height) {
            actor->base.secondaryMotion.x = 0;
            actor->base.secondaryMotion.y = 0;
            actor->base.secondaryMotion.z = 0;
            crow->velocity.x = 0;
            crow->velocity.y = 0;
            crow->velocity.z = 0;
            actor->base.body.motion.x = 0;
            actor->base.body.motion.z = 0;
            actor->base.body.motion.y = 0;
            Crow_SetFlags(crow, CROW_FLAG_BLOCKED);
        }
        if (target.y < height) {
            actor->base.secondaryMotion.y = 0;
            actor->base.body.motion.y = 0;
            crow->velocity.y = 0;
        }
    }
}

/* The wing-beat sound, on the first frame of the animation's sixth cel. */
void Crow_PlayAnimationCue(struct ChaseActor *actor)
{
    struct DisplaySequenceState *sequence =
        &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence;
    if (sequence->index == 5 && sequence->elapsed == 0)
        Sound_PlaySong(0xf6);
}

/* contactQuery, asked every frame on the ground and in flight: the player in sight (tracking
 * flag 2), within 0x200 vertically and nearer than tracking.limit raises reaction flag 0x80
 * and tracking flag 0x10, which lead the shared code to the reactionGate
 * (Crow_TakeOffOnNotice). */
s32 Crow_TryNoticePlayer(struct ChaseActor *actor)
{
    s32 distance;
    struct SceneActorChaseTracking *tracking;
    if (!SceneActorChase_TrackingFlags(&actor->base.tracking, 2))
        return 0;
    distance = actor->base.body.position.y - gPlayers[0]->body.position.y;
    if (distance < 0)
        distance = -distance;
    if (distance > 0x200 || actor->base.tracking.distance >= actor->base.tracking.limit)
        return 0;
    {
        u32 mask = 0x80;
        mask |= actor->base.reactionFlags;
        actor->base.reactionFlags = mask;
    }
    tracking = &actor->base.tracking;
    {
        u32 mask = 0x10;
        mask |= tracking->flags;
        tracking->flags = mask;
    }
    return 1;
}

static inline u8 Crow_GetReactionTracking(struct ChaseActor *actor,
                                          struct SceneActorChaseTracking **out)
{
    struct SceneActorChaseTracking *p = &actor->base.tracking;
    u32 mask = 8;
    u32 value = p->flags & mask;
    *out = p;
    if (value)
        return 1;
    return 0;
}

/* reactionGate: on noticing the player, take off (unless already found, tracking flag 8). */
void Crow_TakeOffOnNotice(struct ChaseActor *actor)
{
    struct SceneActorChaseTracking *tracking;
    u32 bit;
    if (SceneActorChase_QueryMotionFlagComponent(actor, 0x100))
        return;
    if (!Crow_GetReactionTracking(actor, &tracking)) {
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0x10);
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, CROW_ACTION_TAKE_OFF);
        bit = 8;
        bit |= tracking->flags;
        tracking->flags = bit;
        MonsterInit_SetStatusFlags(actor, 0x100000);
    }
}

static inline s32 Crow_ReadScriptValue(void)
{
    if (Script_GetPc())
        return Script_GetValue();
    return 0;
}

static inline u32 Crow_GetPositionCell(struct ContactPosition *position)
{
    s32 x = position->x >> 8;
    s32 z = position->z >> 8;
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        return 0;
    return gTerrainMap->rows[z] + x;
}

inline static s32 Crow_GetGroundHeight(u16 cell, struct ContactPosition *position)
{
    struct SceneActorChaseTerrainOverride *override =
        (void *)TerrainModifiers_FindCellOverride(cell, 1);
    struct SceneActorChaseTerrainCell *data;
    u32 type;
    s32 height;
    if (override)
        data = &override->properties;
    else
        data = &((struct SceneActorChaseTerrainGrid *)gTerrainMap->cells)->cells[cell];
    height = data->attributes;
    type = (u32)height >> 4;
    {
        u32 level = 15;
        level &= height;
        height = level << 8;
    }
    {
        u32 slope;
        if (type == 1)
            goto alongZ;
        if (type == 2)
            goto alongX;
        goto finished;
    alongZ:
        slope = (u8)position->z;

        goto subtract;
    alongX:
        slope = (u8)position->x;

    subtract:
        height -= slope;
    }
finished:
    return height;
}

/* Keyword 'P': circleRange, speed, diveSpeed (at least 26), circleTime (plus 0-63 at random)
 * and a nonzero fifth value for CROW_FLAG_WAIT_FOR_SCRIPT. Keyword 'd': the heading. Keyword
 * 'p': the position, kept as the home (storedPosition, homeCell, ground height); the crow
 * starts on the ground below it. The actor and crow pointers are the same object. */
void Crow_ReadSpawnScript(void *input)
{
    struct RoomActor *actor = input;
    struct Crow *crow = input;
    if (Script_SeekToKeyword('P')) {
        u32 random;
        u32 diveSpeed;
        u32 circleTime;
        u32 *range = &(crow->circleRange);
        *range = Crow_ReadScriptValue();
        crow->speed = Crow_ReadScriptValue();
        diveSpeed = Crow_ReadScriptValue();
        crow->diveSpeed = diveSpeed;
        if (((u8)diveSpeed) <= 0x19)
            crow->diveSpeed = 0x1A;
        gRandomIndex = (gRandomIndex + 1) & 0x3FF;
        random = *((const u16 *)((gRandomIndex * 2) + ((u32)gRandomTable)));
        random &= 0x3F;
        if (Script_GetPc())
            circleTime = Script_GetValue() + random;
        else
            circleTime = random;
        crow->circleTime = circleTime;
        if (Script_GetPc() && Script_GetValue()) {
            u32 mask = CROW_FLAG_WAIT_FOR_SCRIPT;
            u32 *flags = &(crow->flags);
            *flags |= mask;
        }
        {
            u32 *range = &(crow->circleRange);
            *range = (*range) * (*range);
        }
    }
    actor->body.direction = Script_GetKeywordValue('d', 0);
    if (Script_SeekToKeyword('p')) {
        actor->body.position.x = Crow_ReadScriptValue();
        actor->body.position.y = Crow_ReadScriptValue();
        {
            s32 value;
            if (Script_GetPc())
                value = Script_GetValue();
            else
                value = 0;
            actor->body.position.z = value;
        }
        crow->storedPosition = actor->body.position;
        actor->terrainCell = Crow_GetPositionCell(&crow->storedPosition);
        actor->groundHeight = Crow_GetGroundHeight(actor->terrainCell, &crow->storedPosition);
        {
            u16 y = actor->body.position.y;
            actor->heightOffset = y;
            crow->heightOffset = y;
        }
        actor->body.position.y = actor->groundHeight;
        crow->homeCell = actor->terrainCell;
        crow->groundHeight = actor->groundHeight;
    }
}

u32 Crow_PreUpdate(struct ChaseActor *actor)
{
    Crow_UpdateHeight(actor);
    return 1;
}

u32 Crow_PostUpdate(struct ChaseActor *actor)
{
    Crow_StopAtRaisedTerrain(actor);
    return 1;
}

/* Behavior 0: lined up with the player, the crow rises 30 a frame, the speed halved every 4
 * frames, then dives (behavior 1). Over a cell with flags 0x42 (TERRAIN_CELL_BLOCKS_MOVEMENT
 * or 2) it does not rise and flies straight after 20 frames. Measured: entered from action 1
 * six times, each over such a cell (21 frames, then action 4); the rise itself is read. */
void Crow_RiseBeforeDive(struct ChaseActor *actor)
{
    struct Crow *crow = actor->base.context;
    const struct SceneActorChaseTerrainCell *cell;
    u16 flags;
    if (Chase_TakeArrived(actor)) {
        SceneActorChase_SetControl(actor, Crow_PlayRiseAnimation, CROW_CONTROL_RISE);
        crow->velocity.y = 30;
    }
    cell = SceneActorChase_CellProperties(actor->base.terrainCell);
    flags = cell->flags;
    flags &= TERRAIN_CELL_BLOCKS_MOVEMENT | 0x2;
    if (flags) {
        if ((s32)actor->base.stateTimer > 20) {
            SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, CROW_ACTION_FLY_STRAIGHT);
            return;
        }
    } else {
        u16 *speed = SceneActorChase_PrepareAnimationScale(actor, 0xA02F);
        if (actor->base.drawableKind == 0)
            Anim_SetDurationScale(
                &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence,
                *speed);
        else
            Anim_SetFrameDurationScale(
                &((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile, *speed);
        actor->base.heightOffset += crow->velocity.y;
        if (Mod(actor->base.stateTimer, 4) == 0) {
            s32 rise = crow->velocity.y;
            s32 half;
            if (rise >= 0)
                half = rise >> 1;
            else
                half = -(-rise >> 1);
            crow->velocity.y = half;
        }
        if (crow->velocity.y <= 0) {
            SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 2, CROW_BEHAVIOR_DIVE);
            return;
        }
    }
    actor->base.stateTimer++;
}

s32 Div(s32, s32);

void CpuSet(const void *, void *, u32);

static inline void Crow_MakeRecoilVelocity(struct ContactPosition *out, u32 angle, s32 speed)
{
    out->x = Math_ShiftTowardZero(gSineTable[(angle + 64) & 255] * speed, 12);
    out->y = 0;
    out->z = Math_ShiftTowardZero(gSineTable[angle & 255] * speed, 12);
}

void Anim_SetDurationScale(void *, u32);

void Anim_SetFrameDurationScale(void *, u32);

static inline void Crow_SetAnimationSpeed(struct ChaseActor *actor)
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


static inline u8 Crow_ApproachSavedPosition(struct ChaseActor *actor,
                                            struct SceneActorMotionSubject *saved,
                                            struct SceneActorBody *motion, s32 speed)
{
    s16 dx = saved->position.x - ((u16)motion->position.x);
    s16 dz = saved->position.z - ((u16)motion->position.z);
    if ((((dx < 0) ? (-dx) : (dx)) <= 32) && (((dz < 0) ? (-dz) : (dz)) <= 32))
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

/* Behavior 1, the dive. First frame: aim at where the player stands now (curveSubject), with
 * a horizontal speed of diveSpeed; the x and z velocity first hold the frames needed along
 * each axis, which give the vertical speed that brings the crow 32 above the target, and
 * play sound 247. Then each frame: steer to the target (Crow_ApproachSavedPosition), descend
 * (the vertical speed halves every 6 frames); within 32 of the target, or blocked by higher
 * ground, pull up at twice diveSpeed and climb (behavior 2). Measured: 36-72 frames from the
 * take-off to the player's position. */
void Crow_Dive(struct ChaseActor *actor)
{
    struct Crow *crow = actor->base.context;
    struct ContactPosition delta;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        struct ContactPosition *target;
        SceneActorChase_SetControl(actor, Crow_PlayDiveAnimation, CROW_CONTROL_DIVE);
        target = (&crow->curveSubject.position);
        *target = gPlayers[0]->body.position;
        ZeroFill8(&crow->velocity);
        Chase_Delta(&delta, &actor->base.body.position, target);
        actor->base.body.direction = Math_Atan2(delta.x, delta.z);
        crow->velocity.x = Math_ShiftTowardZero(
            gSineTable[(actor->base.body.direction + 64) & 255] * crow->diveSpeed, 12);
        crow->velocity.z =
            Math_ShiftTowardZero(gSineTable[actor->base.body.direction] * crow->diveSpeed, 12);
        crow->velocity.y = 0;
        if (crow->velocity.x)
            crow->velocity.x = Div(delta.x, crow->velocity.x);
        if (crow->velocity.z)
            crow->velocity.z = Div(delta.z, crow->velocity.z);
        if ((crow->velocity.x) > (crow->velocity.z)) {
            if (crow->velocity.x)
                crow->velocity.y = Div(delta.y - 32, crow->velocity.x);
        } else if (crow->velocity.z)
            crow->velocity.y = Div(delta.y - 32, crow->velocity.z);
        Sound_PlaySong(247);
        crow->bobPhase = 0;
    } else {
        Callback_InvokeActor(actor, actor->base.contactQuery.opaque);
        Crow_SetAnimationSpeed(actor);
        *&actor->base.heightOffset += crow->velocity.y;
        if (!Mod(actor->base.stateTimer, 6))
            crow->velocity.y = Math_ShiftTowardZero(crow->velocity.y, 1);
        if (Crow_ApproachSavedPosition(actor, &crow->curveSubject, &actor->base.body,
                                       crow->diveSpeed) ||
            Crow_TestFlags(crow, CROW_FLAG_BLOCKED)) {
            Crow_MakeRecoilVelocity(&actor->base.secondaryMotion, actor->base.body.direction,
                                    crow->diveSpeed * 2);
            SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 2, CROW_BEHAVIOR_CLIMB);
        } else {
            actor->base.stateTimer++;
        }
    }
}

/* Behavior 2: turn around and fly off (control 1) while Crow_UpdateHeight brings the crow back
 * to its flight height; after 80 frames, once within 16 of it, circle again (action 1).
 * Measured: 81 frames, then action 1. */
void Crow_ClimbAfterDive(struct ChaseActor *actor)
{
    s32 delta;
    u16 *scale;
    if (Chase_TakeArrived(actor)) {
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, CROW_CONTROL_FLY);
        actor->base.body.direction += 0x80;
    }
    Callback_InvokeActor(actor, actor->base.contactQuery.opaque);
    if (SceneActorContact_MotionFlags(actor, 0xA02F)) {
        actor->base.animationDurationScale = 0x40;
        scale = &actor->base.animationDurationScale;
    } else {
        u16 value = actor->base.animationDurationScale;
        scale = &actor->base.animationDurationScale;
        if (!value)
            *scale = 0x40;
    }
    if (!actor->base.drawableKind)
        Anim_SetDurationScale(
            &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence,
            *scale);
    else
        Anim_SetFrameDurationScale(
            &((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile, *scale);
    {
        s32 y;
        delta = actor->base.groundHeight;
        y = actor->base.body.position.y + -CROW_FLIGHT_HEIGHT;
        delta -= y;
    }
    if (delta < 0)
        delta = -delta;
    if ((delta <= 16) && (((s32)actor->base.stateTimer) > 80)) {
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, CROW_ACTION_CIRCLE);
    } else {
        ++actor->base.stateTimer;
    }
}

static void *sCrowBehaviorHandlers[] = {
    Crow_RiseBeforeDive,
    Crow_Dive,
    Crow_ClimbAfterDive,
};

void Crow_InstallBehaviorTable(struct ChaseActor *actor)
{
    actor->base.behaviorCallbacks = sCrowBehaviorHandlers;
}

void SceneActorControl_DispatchControl(u8 *);

/* onUpdate, every frame: the height, the state callback, the control, the terrain check. */
u32 Crow_OnUpdate(struct ChaseActor *actor)
{
    u32 i;
    void **callbacks;
    Crow_PreUpdate(actor);
    i = actor->base.state;
    callbacks = actor->base.stateCallbacks;
    Callback_InvokeActor(actor, callbacks[i]);
    SceneActorControl_DispatchControl(actor);
    Crow_PostUpdate(actor);
    return 1;
}

void SceneActor_UpdateActiveCallbacks(u8 *);

/* The registry update (RoomActor.update), every frame: target the player, then the shared
 * active callbacks, which run Crow_OnUpdate. */
u32 Crow_Update(struct ChaseActor *actor)
{
    actor->base.tracking.target = &((struct SceneActorChasePlayer *)gPlayers[0])->target;
    SceneActor_UpdateActiveCallbacks(actor);
    return 0;
}

void Anim_Remove(void *);

void SceneMessages_UnregisterReceiver(void *);

void Shadow_Destroy(void *);

void TerrainOverlay_QueueRemoveActor(void *);

void SceneBody_Unregister(void *);

void SceneActorRegistry_UnlinkActor(void *);

u32 Crow_Destroy(struct ChaseActor *actor)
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

void SceneActorRegistry_SetObjectContext(void *, void *, s32, s32);

void SceneActorReaction_OnEnemyDefault(void);

void SceneActorReaction_ResolveDamage(void);

void SceneActorPlacement_PlayResponseAndResetState(void);

void SceneActorScript_OnCommand(void *actor, const u16 *command);

void SceneActorPlacement_HideActor(void *, s32);

void SceneActorBehavior_InstallCallbackTables(void *);

void SceneActorBehavior_InitializeShadow(void *);

void SceneActorTerrain_ReadScriptParameters(void *);

u8 SceneActorRegistry_LinkActor(void *);

void SceneActorControl_RestoreInactiveDefaults(struct ChaseActor *);
void SceneActorPlacement_ShowActor(struct ChaseActor *, s32);
void SceneActorPlacement_ResumeResetControl(struct RoomActor *);
void SceneActorScript_ApplyRouteStartCommand(struct ChaseActor *, const u16 *);
void SceneActorScript_ApplyTargetResetCommand(struct ChaseActor *, const u8 *);
static void (*sCrowScriptCommands[])() = {
    SceneActorControl_RestoreInactiveDefaults,
    SceneActorPlacement_HideActor,
    SceneActorPlacement_ShowActor,
    SceneActorPlacement_ResumeResetControl,
    SceneActorScript_ApplyRouteStartCommand,
    SceneActorScript_ApplyTargetResetCommand,
    Crow_ScriptTakeOff,
};

extern SceneActorCommandHandler gMonsterBaseScriptCommands[];

static inline void Crow_InitializeBody(struct ChaseActor *actor, u32 *fill)
{
    struct SceneActorBody *body = &actor->base.body;
    struct ContactPosition origin;
    s32 mode, firstLimit, secondLimit;
    s32 scriptVariant;
    actor->base.behaviorFlags = 0;
    actor->base.statusFlags = 0;
    actor->base.enabled = 0;
    actor->base.bounceTenths = 8;
    actor->base.placementFlags = MonsterInit_ReadKeywordHalfword(0x4D, 0);
    MonsterInit_ClearPosition(fill, &origin);
    mode = Script_GetKeywordValue(0x4E, 0);

    MonsterInit_ReadTargeting(&MonsterInit_ReadAttacks(actor)->base.tracking);

    if (Script_SeekToKeyword(0x6C)) {
        firstLimit = MonsterInit_ReadWord(0x12C);
        secondLimit = MonsterInit_ReadWord(0x12C);
    } else {
        firstLimit = 0;
        secondLimit = 0;
    }

    if (Script_GetKeywordValue(0x62, 0))
        MonsterInit_SetStatusFlags(actor, 0x200);
    actor->base.findScript = MonsterInit_ReadKeywordHalfword(0x46, 0);
    actor->base.scriptId = MonsterInit_ReadKeywordHalfword(0x52, 0);

    if (Script_SeekToKeyword(0x41)) {
        MonsterInit_SetInitialHealth(actor, MonsterInit_ReadHalfword(0));
        actor->base.bodyPower = MonsterInit_ReadByte(0);
        actor->base.defense = MonsterInit_ReadByte(0);
        actor->base.contactReward = MonsterInit_ReadByte(0);
        actor->base.bodyAttributes = MonsterInit_ReadHalfword(0);
        actor->base.bodyWeakness = MonsterInit_ReadHalfword(0);
    }

    MonsterInit_InitializeHealth(actor, MonsterInit_GetInitialHealth(actor), firstLimit, secondLimit);

    if (Script_SeekToKeyword(0x58)) {
        actor->base.experience = MonsterInit_ReadWord(0);
        actor->base.fieldA1 = MonsterInit_ReadByte(0);
    }
    actor->base.hudKind = MonsterInit_ReadKeywordHalfword(0x4B, 2);
    scriptVariant = (s16)MonsterInit_ReadKeywordHalfword(0x56, -1);
    if ((s16)scriptVariant < 0)
        scriptVariant = 0xFFFF;
    actor->base.hudLabel = scriptVariant;
    if (Script_GetKeywordValue(0x48, 0))
        MonsterInit_SetStatusFlags(actor, 0x800);

    SceneBody_Init(body, mode, &origin, 0, 4, actor);
    SceneBody_SetSprite(body, MonsterInit_GetDrawableKind(actor) ? 0 : actor->base.drawable);
    SceneBody_SetMovementProbe(body, ((struct Crow *)actor)->base.movementProbe, 0x40, 0x40);
}

static inline void Crow_ReadPalette(struct ChaseActor *actor, u16 base, u16 alternate)
{
    s32 bank;
    u32 currentPalette;
    actor->base.paletteOffset = MonsterInit_ReadKeywordHalfword(0x43, 0);
    actor->base.basePaletteBank = base;
    actor->base.paletteAlternateBank = alternate;
    currentPalette = MonsterInit_GetPaletteOffset(actor);
    currentPalette += 0x1CE;
    MonsterInit_SetAlternatePaletteOffset(actor, (u16)currentPalette);
    bank = MonsterInit_GetPaletteBase(actor) + MonsterInit_GetPaletteOffset(actor);
    if (MonsterInit_GetDrawableKind(actor) == 0)
        AnimData_SelectPaletteBank(
            &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->graphics, bank);
    else
        ((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile.palette =
            (u16 *)(gPaletteBankData + (bank << 5));
    if (MonsterInit_GetDrawableKind(actor) == 1)
        MonsterInit_SetWidgetScriptPalette(
            &((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile,
            SceneActorRegistry_GetTotalLinks());
}

static inline void Crow_InstallCompletionCallbacks(struct ChaseActor *actor)
{
    actor->base.onMessage = SceneActorScript_OnCommand;
    actor->base.update = (SceneActorResultCallback)Crow_Update;
    actor->base.destroy = (SceneActorResultCallback)Crow_Destroy;
}

static inline void Crow_InstallRoutes(struct ChaseActor *actor)
{
    MonsterInit_WriteCommandTable(&actor->base.commandTable.handlers, sCrowScriptCommands);
    actor->base.routeReset = Crow_ResetGroundState;
    actor->base.reactionGate = Crow_TakeOffOnNotice;
    MonsterInit_WriteCallback(&actor->base.contactQuery.opaque,
                              Crow_TryNoticePlayer);
}

/* Builds a Crow from its placement script: the shared MonsterInit keywords, then 'P', 'd',
 * 'p' (Crow_ReadSpawnScript) and 'C' (palette). It starts standing (action 0). The sprite
 * priority test for the Lun and Ghost categories is shared init code that never applies here. */
s32 Crow_Init(void *object)
{
    struct Crow *crow = object;
    struct ChaseActor *actor = object;
    u32 zero; // concession-ok(const-local): CpuSet reads this source word when filling the initial positions.
    struct ContactPosition origin;
    u32 hidden;
    crow->flags = 0;
    SceneActorRegistry_SetObjectContext(actor, actor, 0, 0);
    MonsterInit_SetCategory(actor, MONSTER_CATEGORY_CROW);
    Crow_InitProfile(actor);
    if (MonsterInit_GetDrawableKind(actor) == 0) {
        u8 *heap;
        actor->base.drawable = Heap_Alloc(0x5C);
        Memory_Clear(actor->base.drawable, 0x5C);
        heap = MonsterInit_Drawable(actor);
        MonsterInit_InitializeSprite(heap, 0x5A6E, 0x7B03);
        if (actor->base.category == MONSTER_CATEGORY_LUN || MonsterInit_GetCategory(actor) == MONSTER_CATEGORY_GHOST)
            ((struct ActorSprite *)heap)->priority = 1;
        actor->base.body.direction = 0;
    } else {
        u8 *heap;
        actor->base.drawable = Heap_Alloc(0x80);
        Memory_Clear(actor->base.drawable, 0x80);
        heap = actor->base.drawable;
        MonsterInit_ClearPosition(&zero, &origin);
        MonsterInit_InitializeWidget(heap, 0xCB05, 0x5A6E, &origin);
        actor->base.animationIndex = 0xFF;
    }
    Crow_InitializeBody(actor, &zero);
    Crow_ReadSpawnScript(crow);
    Crow_ReadPalette(actor, 0x1CB, 0x192);

    Crow_InitColliders(actor);
    MonsterInit_InstallOpaqueContactCallbacks(
        actor, Crow_OnUpdate, Crow_GetRouteSpeed, Crow_PlayTurnAnimation, Crow_PlayFlightAnimation,
        Crow_PlayStandingAnimation, 0, Crow_RecoverFromDisplacement, Crow_UpdateDefeat,
        SceneActorReaction_OnEnemyDefault, 0, 0, SceneActorReaction_ResolveDamage,
        SceneActorPlacement_PlayResponseAndResetState);
    Crow_InstallRoutes(actor);
    MonsterInit_SetMotionFlags(actor, 0x60);
    MonsterInit_SetBehaviorFlags(actor, 0x200);
    MonsterInit_SetStatusFlags(actor, 0x02100408);
    SceneActorBehavior_InitializeShadow(actor);
    SceneActorTerrain_ReadScriptParameters(actor);
    hidden = 0;
    if (MonsterInit_TestMotionFlags(actor, 4)) {
        MonsterInit_SetStatusFlags(actor, 0x2000);
        hidden = 1;
    }
    if (hidden != 1) {
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, CROW_ACTION_WAIT_ON_GROUND);
        SceneActorChase_SetControl(actor, MonsterInit_GetStandingControl(actor), CROW_CONTROL_STAND);
    }
    MonsterInit_InitializeRegion(actor);
    if (MonsterInit_TestMotionFlags(actor, 0x40))
        MonsterInit_MaskColliderFlags(&actor->base.colliderA, ~0x100);
    if (Script_GetKeywordValue('S', 0) || !MonsterInit_IsInCurrentRegion(actor))
        SceneActorPlacement_HideActor(actor, 0);
    SceneActorAnimation_SelectDirectionalEntry((void *)actor, CROW_ANIMATION_STAND);
    if (MonsterInit_GetDrawableKind(actor) == 0)
        DisplaySequence_Step(actor->base.drawable);
    else
        Anim_Step(&((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile,
                  actor->base.drawable);
    MonsterInit_ClearReceiver(actor);
    SceneActorBehavior_InstallCallbackTables(actor);
    Crow_InstallActionTable(actor);
    Crow_InstallBehaviorTable(actor);
    actor->base.bounceTenths = 2;
    MonsterInit_SaveControl(MonsterInit_SavedControlOf(actor), actor);
    Crow_InstallCompletionCallbacks(actor);
    if (!SceneActorRegistry_LinkActor(actor))
        return -1;
    return 0;
}

void Crow_Create(void)
{
    void *crow = Heap_Alloc(sizeof(struct Crow));
    if (crow != 0) {
        Memory_Clear(crow, sizeof(struct Crow));
        if (Crow_Init(crow) < 0) {
            Crow_Destroy(crow);
            Heap_Free(crow);
        }
    }
}
