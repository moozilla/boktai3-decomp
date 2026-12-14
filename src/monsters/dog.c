#include "scene/actor/scene_actor_action.h"
#include "scene/motion/scene_actor_chase_direct_arrival.h"
#include "global.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "engine/math/math_shift.h"
#include "scene/actor/scene_actor_visibility.h"
#include "scene/actor/scene_actor_status.h"
#include "scene/motion/scene_actor_availability.h"
#include "player/player.h"
#include "monsters/dog.h"
#include "scene/actor/scene_actor_reset.h"
#include "scene/motion/scene_actor_chase.h"
#include "engine/math/rotation_phase.h"
#include "scene/actor/scene_actor_profile.h"
#include "scene/actor/scene_actor_palette.h"
#include "scene/actor/scene_actor_control_motion.h"
#include "npc/manager/scene_actor_animation.h"
#include "scene/motion/scene_actor_turn.h"
#include "engine/video/display_sequence_inline.h"
#include "scene/actor/scene_actor_state.h"
#include "scene/actor/scene_actor_registry.h"
#include "engine/video/display_sequence.h"
#include "engine/ram.h"
#include "scene/collision/scene_actor_collision.h"
#include "scene/actor/scene_actor_behavior.h"
#include "script/script_utility.h"
#include "scene/motion/scene_actor_chase_reaction.h"
#include "scene/collision/scene_actor_contact_response.h"
#include "scene/collision/scene_actor_contact_list.h"
#include "scene/actor/scene_actor_effects.h"
#include "scene/collision/contact_actor.h"
#include "engine/engine.h"
#include "engine/heap.h"
#include "engine/resource_registry.h"
#include "engine/math/monster_particle_random.h"
#include "scene/actor/scene_actor_reaction.h"
#include "scene/motion/scene_actor_terrain.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "scene/collision/scene_actor_delayed_response.h"
#include "engine/video/render.h"
#include "engine/engine_globals.h"
#include "monsters/scene_actor_init_primitives.h"
#include "monsters/scene_actor_init_group.h"
#include "scene/actor/scene_actor_init_dispatch.h"
#include "monsters/scene_actor_init_graphics.h"
#include "monsters/scene_actor_init_body.h"
#include "scene/actor/scene_actor_init_actor.h"
#include "monsters/ghoul_disc.h"

s32 Div(s32, s32);

void Actor_InitLaunchVelocity(struct ChaseActor *actor)
{
    struct ContactPosition delta;
    Chase_Delta(&delta, &actor->base.body.position, &actor->base.tracking.target->position);
    actor->base.secondaryMotion.x = Div(delta.x, 0x1c);
    actor->base.secondaryMotion.y = 0x20;
    actor->base.secondaryMotion.z = Div(delta.z, 0x1c);
}

u8 Dog_IsAttackReady(struct ChaseActor *sIn);

void Dog_SelectRetreatOrChase(struct ChaseActor *a);

void Dog_SelectTargetAction(struct ChaseActor *actor);

void SceneActorControl_OnIdle(u8 *);

static inline u8 Dog_IsRetreating(struct Dog *dog)
{
    u32 mask = DOG_FLAG_RETREATING;
    if (dog->flags & mask)
        return 1;
    return 0;
}

void Dog_UpdateTargetGate(struct ChaseActor *actor)
{
    struct Dog *context = actor->base.context;
    context->rushTimer = context->rushInterval;
    if (SceneActorChase_TrackingFlags(&actor->base.tracking, 8)) {
        SceneActorChase_ArmGate(actor);
        if (SceneActorChase_MotionFlags(actor, 0x100) || !Dog_IsAttackReady(actor)) {
            if (!Dog_IsRetreating(context))
                Dog_SelectRetreatOrChase(actor);
            return;
        } else {
            Dog_SelectTargetAction(actor);
        }
    } else {
        SceneActorChase_AndWordFlags(&context->flags, ~(DOG_FLAG_RETREAT_DONE | DOG_FLAG_RETREATING));
        SceneActorChase_SetPhase(actor, 1, 0);
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0x10);
    }
    MonsterInit_SetTargetingFlags(&actor->base.tracking, 8);
}

/* Dog_RestoreRoute: unless flags2D4 bit 0x100 is set, restores after a delay, records the follow-up control (chase when flags2D4 & 0x80, else the entry target) and routes back toward the chased object via the route point (provisional name) */

// confidence=low: dog cohort variant of the shared delayed restoration routine.

void Dog_RestoreRoute(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    u16 *flags;
    u32 chasing;

    if (SceneActorContact_QueryMotionField(actor, 0x100, (void *)&flags))
        return;
    SceneActorChase_SetState(actor, 3, 1, 0);
    SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAfterDelay, 0xE);
    chasing = 0x80;
    if (*flags & chasing) {
        actor->base.animationDurationScale = 0x20;
        SceneActorDelay_Prepare(&actor->group.response, group->common.gate.control, 0xC, 0x14);
        if (*flags & chasing) {
            group->common.gate.counter += 0x12C;
            if (group->common.gate.counter > actor->group.common.gate.duration)
                group->common.gate.counter = actor->group.common.gate.duration;
        }
        {
            u16 *field = (u16 *)&group->common.gate.flags;
            u32 mask = 4;
            mask |= *field;
            *field = mask;
        }
    } else {
        SceneActorChase_SetActorFlags(actor, 0x10);
        actor->base.animationDurationScale = 0x20;
        SceneActorDelay_Prepare(&actor->group.response, actor->base.onAlternateEntry, 7, 0x3C);
    }
    Chase_SnapToRoute(group->destination, (u8 *)&group->homeRoute);
    group->destination->pad = 0;
    if (!Chase_TryRoute(actor, group->route, &actor->base.body.position,
                        &actor->base.tracking.target->position))
        Callback_InvokeActor(actor, group->fallback);
}

// confidence=low: chooses response 0x75/0x82/0x87 from target range, heading, and action timers.

static inline u8 Dog_HasFlag(struct Dog *context, u32 mask)
{
    u32 value = context->flags;
    if (value & mask)
        return 1;
    return 0;
}

/* Start an attack: line is the "dogcom.c" source line the response state records. */
static inline void Dog_StartAttack(struct ChaseActor *actor, struct SceneActorChaseGroup *group,
                                   u32 behavior, u32 line)
{
    Chase_SetState(actor, 0, 2, behavior);
    SceneActorChase_SetControl(actor, (void *)SceneActorControl_OnIdle, 0x10);
    SceneActorReaction_ResetResponseState(&group->response, "dogcom.c", line);
}

void Dog_SelectTargetAction(struct ChaseActor *actor)
{
    struct Dog *context = actor->base.context;
    struct SceneActorChaseGroup *nav = &actor->group;
    if (SceneActorContact_MotionFlags(actor, 0x100))
        return;
    if (actor->base.tracking.distance < actor->base.tracking.range) {
        struct ContactPosition delta;
        s32 angle;
        struct ContactPosition *out = &delta;
        struct ContactPosition *from = &actor->base.body.position;
        SceneActorTerrain_Subtract(out, &(actor->base.tracking.target)->position, from);
        angle =
            RotationPhase_HeadingDistance(Math_Atan2(delta.x, delta.z), actor->base.body.direction);
        if (angle <= 23) {
            if (actor->base.paletteOffset == DOG_VARIANT_HOUND ||
                actor->base.paletteOffset == DOG_VARIANT_HOUND_PLUS) {
                if (actor->base.tracking.distance < context->leapAttackRangeSquared &&
                    !context->leapCooldown) {
                    Dog_StartAttack(actor, nav, DOG_BEHAVIOR_LEAP, 0x75);
                    return;
                }

                if (!Dog_HasFlag(context, DOG_FLAG_RETREATING))
                    Dog_SelectRetreatOrChase(actor);
                return;
            } else {
                if (actor->base.tracking.distance < context->leapAttackRangeSquared &&
                    !context->leapCooldown) {
                    Dog_StartAttack(actor, nav, DOG_BEHAVIOR_LEAP, 0x82);
                    return;
                }
                if (actor->base.tracking.distance < context->breathRangeSquared && angle <= 5 &&
                    !context->breathCooldown) {
                    Dog_StartAttack(actor, nav, DOG_BEHAVIOR_BREATH, 0x87);
                    return;
                }
                if (!Dog_HasFlag(context, DOG_FLAG_RETREATING))
                    Dog_SelectRetreatOrChase(actor);
                return;
            }
        }
        if (!Dog_HasFlag(context, DOG_FLAG_RETREATING)) {
            Dog_SelectRetreatOrChase(actor);
        }
    } else {
        if (!Dog_HasFlag(context, DOG_FLAG_RETREATING))
            Dog_SelectRetreatOrChase(actor);
    }
}

static inline s32 Absolute(s32 value)
{
    s32 result = value;
    if (result < 0)
        result = -result;
    return result;
}

static inline u16 Motion(struct ChaseActor *a, u32 mask)
{
    u32 bit = mask;
    u16 *field = &a->base.motionFlags;
    {
        u32 result = *field & bit;
        return result;
    }
}

static inline void SetTurn(struct ChaseActor *a, u32 value)
{
    u32 bits = 7;
    bits &= value;
    a->base.nextDirection = bits;
}

u8 Dog_RequestHeadingTurn(struct ChaseActor *actor, s32 heading)
{
    s32 difference = heading - actor->base.body.direction;
    if (difference > 128)
        difference -= 256;
    else if (difference < -128)
        difference += 256;
    if (Absolute(difference) < actor->base.tracking.sightAngle || actor->base.controlKind == 2)
        return 0;
    SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0x10);
    if (Motion(actor, 0x80))
        Chase_SetBehavior(actor, DOG_ACTION_ENTRY_TRANSITION);
    else
        Chase_SetBehavior(actor, DOG_ACTION_RETURN_ENTRY);
    SetTurn(actor, ((u16)heading + 0x70) >> 5);
    return 1;
}

void Dog_RefreshProfile(struct ChaseActor *actor)
{
    u32 category = actor->base.category;
    s32 count = SceneActorRegistry_CountLivingByCategory(category);

    actor->base.profileMode = count;
    actor->base.profileId = SceneActorProfiles_FindOrAdd(category, count);
}

// confidence=low: clears action gates before resolving the route and stepping its drawable.

void SceneActorMovement_ResolveRoutePosition(void *);

void Dog_ResetActionState(struct ChaseActor *actor)
{
    struct Dog *context = actor->base.context;
    context->flags = 0;
    context->rushTimer = 0;
    context->stolenSlot = -1;
    context->stolenParameter = 0;
    context->turnClockwise = 0;
    context->retreatCount = 0;
    Memory_Clear(&context->leapTarget, sizeof(context->leapTarget));
    SceneActorMovement_ResolveRoutePosition(actor);
    SceneActorAnimation_SelectDirectionalEntry(&actor->base, DOG_ANIM_STAND);
    DisplaySequence_StepState(
        actor->base.drawable,
        &((struct SceneActorControlMotionDrawable *)actor->base.drawable)->sequence);
}

void Dog_OnClearActivityFlag(struct ChaseActor *actor)
{
    u32 *statusFlags = &actor->base.statusFlags;
    u32 mask = ~2;
    *statusFlags = *statusFlags & mask;
}

extern s16 gSineTable[];

/* How far each frame of the walk (row 0) and of the chase run (row 1) moves the Dog. */
static u16 sDogStepSpeeds[][8] = {{0x1C2, 0x1E0, 0x1E0, 0x21C, 0x1C2, 0x1CB, 0x1CB, 0x21C},
                                      {0x320, 0x500, 0x230, 0x168, 0x12C, 0x132, 0x132, 0x168}};

void SpriteEffectController_Create(void *, const void *, s32, u32, u32, u32, u32, u32, u32, u32,
                                   u32, u32, s32, s32, s32, s32, s32, s32);

static inline void AddPosition(struct ContactPosition *out, const struct ContactPosition *a,
                               const struct ContactPosition *b)
{
    out->x = b->x + a->x;
    out->y = b->y + a->y;
    out->z = b->z + a->z;
}

static inline void SetDirectionOffset(struct ContactPosition *position, u32 angle, s32 distance)
{
    position->x = Math_ShiftTowardZero(gSineTable[(angle + 0x40) & 0xFF] * distance, 12);
    position->y = 0;
    position->z = Math_ShiftTowardZero(gSineTable[angle] * distance, 12);
}

/* The animation query: the step for the current frame of the walk or run sequence. The Hot Dog
 * and Ice Dog leave a footprint effect behind on frames 1, 5 and 7. */
u16 Dog_GetStepSpeed(struct ChaseActor *actor)
{
    struct DisplaySequenceState *sequence =
        &((struct SceneActorControlMotionDrawable *)actor->base.drawable)->sequence;
    u32 running;
    u16 *paletteOffset;
    u32 palette;
    union SceneActorRegistryPackedPosition position;
    struct ContactPosition offset;
    struct ContactPosition velocity;

    if (sequence->elapsed == 0) {
        running = SceneActorChase_QueryMotionFlags(actor, 0x80) != 0;
        MonsterInit_SetStatusFlags(actor, 0x10000);
        palette = actor->base.paletteOffset;
        paletteOffset = &actor->base.paletteOffset;
        if (palette == DOG_VARIANT_HOT_DOG || palette == DOG_VARIANT_ICE_DOG) {
            if (sequence->index == 7 || sequence->index == 5 || sequence->index == 1) {
                position.packed.x = (ParticleRandom_ReadDirectSample(gRandomTable) & 63) - 48;
                position.packed.z = (ParticleRandom_ReadDirectSample(gRandomTable) & 63) - 48;
                AddPosition(&position.position, &position.position, &actor->base.body.position);
                SetDirectionOffset(&offset, (actor->base.body.direction + 0x80) & 0xFF, 0x50);
                AddPosition(&position.position, &position.position, &offset);
                position.position.y = actor->base.body.position.y;
                ZeroFill8(&velocity);
                if (*paletteOffset == DOG_VARIANT_HOT_DOG) {
                    s32 lifetime =
                        (ParticleRandom_ReadDirectSample((const u16 *)RANDOM_TABLE_ADDR) & 63) + 20;
                    SpriteEffectController_Create(&position, &velocity, 0x1C1A, 0xD1B8, 3, 0, 0x31,
                                                  0, 1, 0, 0, lifetime, 4, 1, 0x200004, 30, 8, 8);
                } else {
                    SpriteEffectController_Create(&position, &velocity, 0x1C1A, 0xD1B8, 0x12, 0,
                                                  0x11, 0, 1, 0, 0, 0, 4, 1, 0x400008, 30, 8, 8);
                }
            }
        }
        return sDogStepSpeeds[running][sequence->index & 7];
    }
    return 0;
}

void Dog_SelectRunProfile(struct ChaseActor *actor)
{
    struct SceneActorProfileEntry *entry =
        SceneActorProfiles_GetEntryAddress(actor->base.profileId, actor->base.profileMode, 0);

    {
        u16 hurrying = SceneActorChase_QueryMotionFlagComponent(actor, 0x280);

        if (hurrying) {
            u8 *walk;
            u32 zero;
            u32 four = 4;
            zero = 0;
            walk = &entry[1].value;
            entry[1].value = four;
            walk[1] = zero;
        } else {
            entry[1].value = 3;
            entry[1].flags = hurrying;
        }
    }

    {
        if (SceneActorChase_QueryMotionFlagComponent(actor, 0x200))
            actor->base.animationDurationScale = 0x20;
    }
}

void Dog_OnBodyCollision(struct ContactCollider *collider, s32 other, s32 owner);

void Dog_OnSensorContact(struct ContactCollider *unused, struct ContactCollider *other,
                         struct ChaseActor *actor);

void Dog_OnAttackContact(struct ContactCollider *collider, struct ContactCollider *other,
                         struct ChaseActor *actor);

void SceneActorCollision_InitBody(struct ChaseActor *, void *, void *, void *, void *);

void SceneActorCollision_InitAttack(struct ChaseActor *, void *, void *, void *, u32, void *);

void SceneActorCollision_InitExternalAttack(struct ChaseActor *, struct ContactCollider *, void *,
                                            void *, void *, u32, void *);

void Dog_InitColliders(struct ChaseActor *actor)
{
    u32 mask;
    struct ContactCollider *collider;
    struct ContactPackedVector bodySize, bodyOffset, attackSize, attackOffset, externalSize,
        externalOffset;
    struct Dog *context = actor->base.context;
    bodySize.x = 0x40;
    bodySize.y = 0x80;
    bodySize.z = 0x40;
    bodyOffset.x = 0;
    bodyOffset.y = 0x80;
    bodyOffset.z = 0;
    SceneActorCollision_InitBody(actor, &bodySize, &bodyOffset, Dog_OnBodyCollision, actor);
    attackSize.x = 0x40;
    attackSize.y = 0x78;
    attackSize.z = 0x40;
    attackOffset.x = 0;
    attackOffset.y = 0x80;
    attackOffset.z = 0;
    SceneActorCollision_InitAttack(actor, &attackSize, &attackOffset, Dog_OnSensorContact, 0,
                                   actor);
    externalSize.x = 0;
    externalSize.y = 0x78;
    externalSize.z = 0;
    externalOffset.x = 0;
    externalOffset.y = 0x80;
    externalOffset.z = 0;
    SceneActorCollision_InitExternalAttack(actor, &context->collider, &externalSize,
                                           &externalOffset, Dog_OnAttackContact, 1, actor);
    mask = 0x100;
    collider = &context->collider;
    mask |= collider->flags;
    collider->flags = mask;
}

// confidence=low: places forward collider and selects direction-dependent contact bounds.

void Collider_SetPosition(void *, void *, u32);

static inline u8 TestContext(struct Dog *context, u32 mask, u32 **out)
{
    u32 *field = &context->flags;
    u32 value = *field & mask;
    *out = field;
    if (value)
        return 1;
    return 0;
}

void Dog_UpdateCollisionBounds(struct ChaseActor *actor)
{
    union SceneActorRegistryPackedPosition position;
    union SceneActorRegistryPackedPosition wide;
    union SceneActorRegistryPackedPosition narrow;
    struct Dog *context = actor->base.context;
    s32 heading;
    u32 *flags;
    if (SceneActor_ActionsBlocked(actor))
        return;
    position.position = actor->base.body.position;
    heading = Math_ShiftTowardZero((actor->base.body.direction + 32) & 255, 6) << 6;
    if (TestContext(context, DOG_FLAG_BREATH, &flags)) {
        position.packed.x += Math_ShiftTowardZero(gSineTable[(heading + 64) & 255] << 9, 12);
        position.packed.z += Math_ShiftTowardZero(gSineTable[heading & 255] << 9, 12);
    } else {
        position.packed.x += Math_ShiftTowardZero(gSineTable[(heading + 64) & 255] << 7, 12);
        position.packed.z += Math_ShiftTowardZero(gSineTable[heading & 255] << 7, 12);
    }
    Collider_SetPosition(&context->collider, &position, 0);
    context->collider.direction = heading;
    position.position = actor->base.body.position;
    switch (Math_ShiftTowardZero(heading, 6)) {
        case 0:
        case 2:
            if (WordFlags_Has(DOG_FLAG_BREATH, flags)) {
                wide.packed.x = 240;
                wide.packed.z = 128;
            }
            narrow.packed.x = 120;
            narrow.packed.z = 64;
            break;
        case 1:
        case 3:
            if (WordFlags_Has(DOG_FLAG_BREATH, flags)) {
                wide.packed.x = 128;
                wide.packed.z = 240;
            }
            narrow.packed.x = 64;
            narrow.packed.z = 120;
            break;
    }
    narrow.packed.y = 100;
    {
        struct ContactCollider *collider = &actor->base.colliderB;
        collider->bounds = *(struct ContactPosition *)&narrow;
        Collider_SetPosition(collider, &position, 0);
    }
    {
        struct ContactCollider *collider = &actor->base.colliderA;
        collider->bounds = *(struct ContactPosition *)&narrow;
        Collider_SetPosition(collider, &position, 0);
    }
    if (WordFlags_Has(DOG_FLAG_BREATH, flags))
        (&context->collider)->bounds = *(struct ContactPosition *)&wide;
    else
        (&context->collider)->bounds = *(struct ContactPosition *)&narrow;
}

void Dog_TickAttackCooldowns(struct ChaseActor *actor)
{
    struct Dog *context = actor->base.context;
    if (context->leapCooldown)
        context->leapCooldown--;
    if (context->breathCooldown)
        context->breathCooldown--;
}

void Dog_UpdateActionCooldown(struct ChaseActor *actor)
{
    struct Dog *context = actor->base.context;
    if (context->actionCooldown)
        context->actionCooldown--;
}

static inline u8 Dog_IsRushDue(void **slot)
{
    if (((struct Dog *)*slot)->flags & DOG_FLAG_RUSH_DUE)
        return 1;
    return 0;
}

static inline void Dog_StartRush(struct ChaseActor *actor)
{
    Chase_SetBehavior(actor, DOG_ACTION_RUSH);
    {
        u32 *flags;
        s32 mask;
        struct Dog *ctx;
        ctx = actor->base.context;
        flags = &ctx->flags;
        mask = ~DOG_FLAG_RUSH_DUE;
        *flags &= mask;
    }
}

void Dog_TickRushTimer(struct ChaseActor *actor)
{
    struct Dog *dog = actor->base.context;
    u32 mask;
    if (SceneActor_ActionsBlocked(actor))
        return;
    mask = 0xE33F;
    if (mask & actor->base.motionFlags)
        return;
    if (SceneActorTurn_ActorFlags(actor, 0x10))
        return;
    if (actor->base.controlKind > 1)
        return;
    if (dog->rushTimer) {
        dog->rushTimer--;
        return;
    }
    if (actor->base.motionFlags & 0x80)
        dog->rushTimer = dog->rushIntervalChasing;
    else
        dog->rushTimer = dog->rushInterval;
    WordFlags_Set(DOG_FLAG_RUSH_DUE, &dog->flags);
    if (Dog_IsRushDue(&actor->base.context)) {
        Dog_StartRush(actor);
    }
}

void Dog_RunDropScript(struct RoomActor *actor)
{
    s32 values[12];
    struct ScriptUtilityArguments arguments;
    struct Dog *context;
    u32 mask = 0x80000;
    if (actor->statusFlags & mask)
        return;
    context = actor->context;
    if (!actor->dropScript)
        return;
    values[0] = actor->body.position.x;
    values[1] = actor->body.position.y;
    values[2] = actor->body.position.z;
    values[3] = actor->scriptArguments[0];
    values[4] = actor->scriptArguments[1];
    values[5] = actor->scriptArguments[2];
    if (context->stolenSlot < 0) {
        values[6] = -1;
        values[7] = -1;
    } else {
        values[6] = context->stolenKind;
        values[7] = context->stolenParameter;
    }
    values[8] = actor->category;
    values[9] = actor->paletteOffset;
    values[10] = actor->hitAttributes;
    values[11] = -1;
    arguments.count = 12;
    arguments.values = values;
    Script_Call(actor->dropScript, &arguments);
}

u8 SceneActorTerrain_CanTraverseCell(u32, u32, u32, u32);

static inline s8 TurnClockwise(struct Dog *context)
{
    return context->turnClockwise;
}

#define SetTurnClockwise(object_, value_)                                                          \
    do {                                                                                           \
        struct Dog *context_ = (object_);                                                          \
        s16 offset_ = (u32) & ((struct Dog *)0)->turnClockwise;                                    \
        *((u8 *)context_ + offset_) = (value_);                                                    \
    } while (0)

static inline void *GroupRoute(void *object)
{
    struct SceneActorChaseGroup *group = object;
    s16 offset = (u32) & ((struct SceneActorChaseGroup *)0)->route;
    return *(void **)((u8 *)group + offset);
}

static inline u32 CellShape(struct EngineMap **terrain, u32 cell)
{
    u8 *data = TerrainModifiers_FindCellOverride(cell, 1);
    if (data)
        data += 4;
    else
        data = (*terrain)->cells + (cell * 4 + 12);
    return *data >> 4;
}

static inline void Dog_CaptureRoutePosition(struct ContactPosition **out, struct ChaseActor *actor)
{
    *out = &actor->base.body.position;
}

/* Scan candidate cells, preserve the interruption map owner, then start the route. */

static inline u32 SelectRetreat(struct ChaseActor *actor, u32 priorDirection, s32 steps)
{
    struct Dog *context = actor->base.context;
    struct SceneActorChaseGroup *group = &actor->group;
    struct ContactPosition center;
    struct ContactPosition *routePosition;
    s32 tries = 0;
    s32 chosen;

    do {
        {
            u32 cell, height, shape;
            s32 next, i;
            struct ContactPosition *position;
            struct EngineMap **terrain, **completion;
            cell = actor->base.terrainCell;
            position = &actor->base.body.position;
            Dog_CaptureRoutePosition(&routePosition, actor);
            terrain = &gTerrainMap;
            height = SceneActorChase_HeightAt(cell, position);
            shape = CellShape(terrain, cell);
            switch (Math_ShiftTowardZero(actor->base.body.direction + 32, 6) & 3) {
                case 0:
                    next = cell + 1;
                    i = 0;
                    do {
                        if (!SceneActorTerrain_CanTraverseCell(cell, next, height, shape))
                            break;
                        next++;
                        i++;
                    } while (i < steps);
                    chosen = next - 1;
                    goto scanDone;
                case 1:
                    next = cell + Ghoul_MapWidth(terrain);
                    i = 0;
                    completion = (struct EngineMap **)0x030052F4;
                    do {
                        if (!SceneActorTerrain_CanTraverseCell(cell, next, height, shape))
                            goto finishSouth;
                        next += Ghoul_MapWidth(terrain);
                        i++;
                    } while (i < steps);
                    chosen = next - Ghoul_MapWidth(completion);
                    goto scanDone;
                case 2:
                    next = cell - 1;
                    i = 0;
                    do {
                        if (!SceneActorTerrain_CanTraverseCell(cell, next, height, shape))
                            break;
                        next--;
                        i++;
                    } while (i < steps);
                    chosen = next + 1;
                    goto scanDone;
                case 3:
                    next = cell - Ghoul_MapWidth(terrain);
                    i = 0;
                    completion = (struct EngineMap **)0x030052F4;
                    do {
                        if (!SceneActorTerrain_CanTraverseCell(cell, next, height, shape))
                            goto finishNorth;
                        next -= Ghoul_MapWidth(terrain);
                        i++;
                    } while (i < steps);
                    chosen = next + Ghoul_MapWidth(completion);
                    goto scanDone;
                finishSouth:
                    chosen = next - Ghoul_MapWidth(terrain);
                    goto scanDone;
                finishNorth:
                    chosen = next + Ghoul_MapWidth(terrain);
                    goto scanDone;
                default:
                    chosen = actor->base.terrainCell;
                    goto scanDone;
            }

        scanDone:;
        }
        if (chosen != actor->base.terrainCell)
            goto selected;
        if (TurnClockwise(context))
            actor->base.body.direction += 64;
        else
            actor->base.body.direction -= 64;
        tries++;
    } while (tries <= 3);
selected: {
    u32 index = (gRandomIndex + 1) & 1023;
    s32 value;
    gRandomIndex = index;
    value = *(const u8 *)(RANDOM_TABLE_ADDR + index * 2);
    if (value <= 127)
        SetTurnClockwise(context, 1);
    else
        SetTurnClockwise(context, 0);
}
    actor->base.body.direction = priorDirection;
    SceneActorChase_CellCenter(chosen, &center);
    {
        if (Chase_TryRoute(actor, GroupRoute(group), routePosition, &center)) {
            context->retreatCount++;
            return 1;
        }
        Callback_InvokeActor(actor, group->fallback);
    }
    return 0;
}

u8 Dog_SelectRetreatDirection(struct ChaseActor *actor, u32 priorDirection)
{
    return SelectRetreat(actor, priorDirection, 1);
}

u8 Dog_IsAttackReady(struct ChaseActor *actor)
{
    struct Dog *context = actor->base.context;
    u16 cooldown;
    if (actor->base.paletteOffset == DOG_VARIANT_HOUND ||
        actor->base.paletteOffset == DOG_VARIANT_HOUND_PLUS)
        cooldown = context->leapCooldown;
    else {
        if (context->leapCooldown == 0)
            return 1;
        cooldown = context->breathCooldown;
    }
    if (cooldown != 0)
        return 0;
    return 1;
}

void SceneActorTarget_ResetContactResponse(struct RoomActor *);

static inline u8 BoolOf(u32 v)
{
    if (v)
        return 1;
    return 0;
}

s32 Dog_ResolvePendingObject(struct ChaseActor *actor)
{
    struct ChaseActor *owner = actor;
    s32 *pendingId = &owner->base.spottedObjectId;
    struct SceneActorChaseTracking *state;
    if (*pendingId > 0) {
        struct ContactPosition delta;
        SceneActorTarget_ResetContactResponse((void *)owner);
        SceneActorChase_ClearFlagComponent((void *)&owner->group.common.gate.flags, 2);
        SceneActorChase_SetReactionFlags(owner, 0x80);
        state = &owner->base.tracking;
        SceneActorContact_SetTrackingFlags((struct SceneActorContactTracking *)state, 0x10);
        state->target = SceneActorContacts_FindObjectById(*pendingId);
        SceneActorContact_SaveTargetCell(owner, Chase_CellAt(&state->target->position));
        Chase_Delta(&delta, &owner->base.body.position, &state->target->position);
        owner->base.body.direction = Math_Atan2(delta.x, delta.z);
        {
            u32 *flags = &((struct Dog *)owner->base.context)->flags;
            u32 mask = ~(DOG_FLAG_RETREAT_DONE | DOG_FLAG_RETREATING);
            *flags &= mask;
        }
        return 1;
    } else {
        struct SceneActorChaseTracking *tracking = &owner->base.tracking;
        u32 mask2 = 2;
        u32 tracked = tracking->flags & mask2;
        state = tracking;
        if (BoolOf(tracked)) {
            u32 mask = ~0x10;
            mask &= (state)->flags;
            (state)->flags = mask;
        }
        return 0;
    }
}

u8 Dog_SelectRetreatDirection(struct ChaseActor *actor, u32 priorDirection);

u8 SceneActorTarget_TrySelectNearestParticipant(struct ChaseActor *);

void Dog_WaitUntilAttackReady(struct ChaseActor *a);

void Dog_SelectRetreatOrChase(struct ChaseActor *actor)
{
    struct Dog *context = actor->base.context;
    struct SceneActorChaseGroup *group = &actor->group;
    SceneActorReaction_ResetResponseState(&group->response, "dogcom.c", 0x2AA);
    if (context->retreatCount <= 3) {
        if (actor->base.tracking.distance < context->retreatRangeSquared ||
            !Dog_IsAttackReady(actor)) {
            if (context->retreatCount <= 3) {
                u32 saved = actor->base.body.direction;
                actor->base.body.direction = actor->base.tracking.heading + 128;
                if (Dog_SelectRetreatDirection(actor, saved)) {
                    SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0x10);
                    Chase_SetBehavior(actor, DOG_ACTION_RETREAT);
                }
                return;
            }
        }
        if (actor->base.tracking.distance > context->chaseRangeSquared) {
            if (actor->base.controlKind == 0x1A)
                return;
            if ((*(u32 *)&actor->base.state & 0xFFFFFF) == 0xC0000)
                return;
            if (Chase_Test(gEngineFlags, 0x4800)) {
                if (!SceneActorTarget_TrySelectNearestParticipant(actor))
                    return;
            } else
                SceneActorChase_TrackPlayer(actor);
            {
                void *route = group->route;
                if (!Chase_TryRoute(actor, route, &actor->base.body.position,
                                    &actor->base.tracking.target->position)) {
                    Callback_InvokeActor(actor, group->fallback);
                    return;
                }
            }
            SceneActorChase_SetControl(actor, group->common.gate.control, 0x1A);
            Chase_SetBehavior(actor, DOG_ACTION_CONTACT_ROUTE);
            return;
        }
    }
    {
        u32 state = 3;
        u32 phase = 1;
        actor->base.state = state;
        actor->base.phase = phase;
        actor->base.behavior = 0;
        actor->base.stateTimer = 0;
        actor->base.stateEntered = phase;
    }
    SceneActorChase_SetControl(actor, Dog_WaitUntilAttackReady, DOG_CONTROL_WAIT_TO_ATTACK);
}

void Dog_TickTurnDelay(struct Dog *dog)
{
    if (dog->turnDelay)
        dog->turnDelay--;
}

u8 InventorySlot_PickRandom(s16 *, s16 *, s16 *);

s32 FloatingItemEffect_Spawn(s32, s32, s32, s32, void *, void *, s32, void *);

void Inventory_ClearItemSlot(u32);

s32 Math_Atan2(s32, s32);

static inline u8 Dog_TracksPlayer(struct ChaseActor *actor)
{
    u32 mask = 2;
    if (actor->base.placementFlags & mask)
        return 1;
    return 0;
}

static inline void Dog_ClearResponseFlags(void *object)
{
    struct ChaseActor *actor = object;
    actor->base.hitAttributes = 0;
    actor->base.hitReactionFlags = 0;
}

static inline void Dog_CopyContactCost(struct ContactCollider *collider, struct ChaseActor *actor)
{
    collider->cost = actor->base.reactionSoundVariant;
}

void Dog_OnItemContact(void *unused, struct ContactCollider *contact, struct ChaseActor *actor)
{
    struct Dog *context;
    u32 palette;
    struct SceneActorEffectsOffset position;
    s32 responseValue, health;
    s32 dx;
    s32 dz;
    if (SceneActorChase_Test(gEngineFlags, 0x4800))
        return;
    if (contact->contactFlags != 1)
        return;
    context = actor->base.context;
    palette = actor->base.paletteOffset;
    if (context->stolenSlot >= 0)
        return;
    if (palette && palette != 2)
        return;
    position = *(struct SceneActorEffectsOffset *)&((struct SceneActorChasePlayer *)gPlayers[0])
                    ->target.position;
    position.y += 200;
    if (!InventorySlot_PickRandom(&context->stolenSlot, &context->stolenKind,
                                  &context->stolenParameter))
        return;
    if (FloatingItemEffect_Spawn(0, context->stolenKind, 3, 0, &position,
                                 &actor->base.body.position, 24, actor) < 0) {
        SceneActorChase_SetFlagComponent((struct SceneActorChaseFlags16 *)&context->stolenSlot,
                                         0xFFFF);
        return;
    }
    Inventory_ClearItemSlot(context->stolenSlot);
    switch (context->stolenKind) {
        case 2:
        case 5:
        case 14:
            break;
        default:
            return;
    }
    responseValue = Div((u16)actor->base.defaultHealth * context->itemDamagePercent, 100);
    health = actor->base.health;
    if (health - responseValue <= 0)
        actor->base.reactionSoundVariant = health;
    else
        actor->base.reactionSoundVariant = responseValue;
    context->stolenSlot = -1;
    actor->base.tracking.target = &((struct SceneActorChasePlayer *)gPlayers[0])->target;
    actor->base.hitOwners = 1;
    Dog_ClearResponseFlags(actor);
    responseValue = 0;
    actor->base.hitAttributes = responseValue;
    actor->base.hitReactionFlags = responseValue;
    Dog_CopyContactCost(&actor->base.colliderA, actor);
    actor->base.colliderA.responseParameter = 1;
    actor->base.colliderA.responseValue = 30;
    actor->base.hitResultFlags = 1;
    if (Dog_TracksPlayer(actor))
        actor->base.tracking.target = &((struct SceneActorChasePlayer *)gPlayers[0])->target;
    else if (!actor->base.tracking.target)
        return;
    dx = actor->base.tracking.target->position.x - actor->base.body.position.x;
    dz = actor->base.tracking.target->position.z - actor->base.body.position.z;
    actor->base.tracking.heading = Math_Atan2(dx, dz);
    actor->base.tracking.distance = dx * dx + dz * dz;
}

u32 DebrisMote_CreateWithOptions(void *, void *, s32, s32, s32);

void Dog_SpawnBreathMote(void *position, u32 palette)
{
    struct ContactPackedVector velocity;
    struct ContactPackedVector *planar;
    u32 randomOrigin;
    const u16 *earlyTable;
    u32 sampleOrigin;
    s32 heading;
    s32 speed, vertical;

    /* The recovered bank origin cancels when converting a sample address to its table offset. */
    randomOrigin = (u32)&gHeapHead + RESOURCE_REGISTRY_ENTRIES_ADDR;
    earlyTable = (const u16 *)RANDOM_TABLE_ADDR;
    heading = ParticleRandom_ReadDirectSample(earlyTable) & 255;
    {
        s32 raw = ParticleRandom_ReadDirectSample(earlyTable);
        s32 speedMask = 31;
        planar = &velocity;
        raw &= speedMask;
        speed = raw;
    }
    {
        s32 rawX;
        rawX = gSineTable[(heading + 64) & 255] * speed;
        sampleOrigin = randomOrigin;
        planar->x = Math_ShiftTowardZero(rawX, 12);
        planar->y = 0;
        planar->z = Math_ShiftTowardZero(gSineTable[heading] * speed, 12);
    }
    vertical =
        ((ParticleRandom_ReadRelativeSample(sampleOrigin, (const u16 *)RANDOM_TABLE_ADDR)) & 63) -
        48;
    velocity.y = vertical;
    if (palette == DOG_VARIANT_HOT_DOG)
        DebrisMote_CreateWithOptions(position, &velocity, 60, 3, 3);
    else
        DebrisMote_CreateWithOptions(position, &velocity, 60, 4, 3);
}

void Dog_OnSensorContact(struct ContactCollider *unused, struct ContactCollider *other,
                         struct ChaseActor *actor)
{
    int mask;
    u32 *flags;
    if ((ActorStatus_IsDown(actor) == 0) && (other->contactFlags & 0xF)) {
        actor->base.spottedObjectId = other->collisionId;
        flags = &actor->base.statusFlags;
        mask = 0xFEFFFFFF;
        *flags &= mask;
    }
}

void Dog_OnAttackContact(struct ContactCollider *collider, struct ContactCollider *other,
                         struct ChaseActor *actor)
{
    union SceneActorRegistryPackedPosition position;
    struct ContactPosition delta;
    struct ChaseActor *facingActor = actor;
    if (ActorStatus_IsDown(actor))
        return;
    position.position = *(struct ContactPosition *)&collider->x;
    switch ((((facingActor->base.body.direction + 0x20) & 0xFF) >> 6)) {
        case 0:
            position.packed.x -= 0x100;
            break;
        case 1:
            position.packed.z -= 0x100;
            break;
        case 2:
            position.packed.x += 0x100;
            break;
        case 3:
            position.packed.z += 0x100;
            break;
    }
    Chase_Delta(&delta, &position.position, (struct ContactPosition *)&other->x);
    collider->direction = Math_Atan2(delta.x, delta.z);
    if (!ActorStatus_IsDown(actor) && (other->contactFlags & 0xF)) {
        u32 *flags;
        s32 mask;
        actor->base.spottedObjectId = other->collisionId;
        flags = &actor->base.statusFlags;
        mask = 0xFEFFFFFF;
        *flags &= mask;
    }
}

void SceneActorReaction_HandleColliderContact(struct ContactCollider *, s32, s32);

void Dog_OnBodyCollision(struct ContactCollider *collider, s32 other, s32 owner)
{
    if (SceneActorTurn_Flags(&collider->flags, 0x800) == 0)
        SceneActorReaction_HandleColliderContact(collider, other, owner);
}

void SceneActorAnimation_SelectDirectionalEntry(struct RoomActor *, s32);

void Dog_PlayWalkAnimation(struct ChaseActor *actor)
{
    if (actor->base.controlEntered != 0)
        actor->base.controlEntered = 0;
    SceneActorAnimation_SelectDirectionalEntry(&actor->base, DOG_ANIM_WALK);
}

void Dog_PlayStandAnimation(struct ChaseActor *actor)
{
    if (actor->base.controlEntered != 0)
        actor->base.controlEntered = 0;
    SceneActorAnimation_SelectDirectionalEntry(&actor->base, DOG_ANIM_STAND);
}

u32 Route_GetCurrentPointFacing(void *);

/* Half of a facing octant, rounded toward zero. */
void Dog_UpdateCardinalTurn(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    struct SceneActorBody *motion = &actor->base.body;
    struct DisplaySequenceState *sequence;
    u16 *motionFlags;
    u8 prepared = SceneActorReaction_TakePrepared(actor);
    s32 direction, target, delta;
    u32 oldDuration;

    motionFlags = &actor->base.motionFlags;
    if (prepared) {
        actor->base.body.direction =
            (SceneActorTurn_Cardinal(actor->base.body.direction) << 6) - 0x40;
        direction = SceneActorTurn_Cardinal(actor->base.body.direction);
        if (actor->base.behavior != DOG_ACTION_RETURN_ENTRY && !SceneActorTurn_Flags(motionFlags, 0x480)) {
            target = (((u16)Route_GetCurrentPointFacing(motion->currentRoute) + 0x70) >> 5) & 7;
            actor->base.nextDirection = target;
        } else {
            target = actor->base.nextDirection;
        }
        if (direction == Math_ShiftTowardZero(target, 1)) {
            actor->base.stepDone = 1;
            if (SceneActorTurn_Flags(motionFlags, 0x400)) {
                SceneActorAnimation_SelectDirectionalEntry((void *)actor, DOG_ANIM_STAND);
                SceneActorChase_SetState(actor, 3, 1, 0);
                SceneActorChase_SetControl(actor, group->turnControl, 0x1B);
            } else {
                SceneActorAnimation_SelectDirectionalEntry((void *)actor, DOG_ANIM_STAND);
            }
            return;
        }
        switch (direction) {
            case 0:
                if ((u32)(target - 2) <= 3) {
                    SceneActorTurn_SelectAnimation(actor, DOG_ANIM_TURN, 1, 0);
                    SceneActorChase_SetActorFlags(actor, 0x10000);
                } else {
                    SceneActorTurn_SelectAnimation(actor, DOG_ANIM_TURN, 0, 1);
                    SceneActorChase_ClearWordFlags(&actor->base.behaviorFlags, 0x10000);
                }
                break;
            case 1:
                if ((u32)(target - 4) <= 3) {
                    SceneActorTurn_SelectAnimation(actor, DOG_ANIM_TURN, 2, 0);
                    SceneActorChase_SetActorFlags(actor, 0x10000);
                } else {
                    SceneActorTurn_SelectAnimation(actor, DOG_ANIM_TURN, 3, 0);
                    SceneActorChase_ClearWordFlags(&actor->base.behaviorFlags, 0x10000);
                }
                break;
            case 2:
                if ((u32)(target - 1) > 4) {
                    SceneActorTurn_SelectAnimation(actor, DOG_ANIM_TURN, 3, 1);
                    SceneActorChase_SetActorFlags(actor, 0x10000);
                } else {
                    SceneActorTurn_SelectAnimation(actor, DOG_ANIM_TURN, 2, 1);
                    SceneActorChase_ClearWordFlags(&actor->base.behaviorFlags, 0x10000);
                }
                break;
            case 3:
                if ((u32)target <= 3) {
                    SceneActorTurn_SelectAnimation(actor, DOG_ANIM_TURN, 0, 0);
                    SceneActorChase_SetActorFlags(actor, 0x10000);
                } else {
                    SceneActorTurn_SelectAnimation(actor, DOG_ANIM_TURN, 1, 1);
                    SceneActorChase_ClearWordFlags(&actor->base.behaviorFlags, 0x10000);
                }
                break;
        }
        actor->base.restart = 0;
    }
    sequence = &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence;
    if (sequence->elapsed == 1) {
        if (SceneActorTurn_ActorFlags(actor, 0x10000))
            motion->direction += 0x20;
        else
            motion->direction -= 0x20;
    }
    oldDuration = actor->base.animationDurationScale;
    if (SceneActorTurn_Flags(motionFlags, 0x80))
        actor->base.animationDurationScale = Div(0x40, 3);
    SceneActorTurn_ApplyDuration(actor, motionFlags);
    actor->base.animationDurationScale = oldDuration;
    if (actor->base.restart) {
        s32 current = ((actor->base.body.direction + 0x70) >> 5) & 7;
        delta = actor->base.nextDirection - current;
        if (delta < 0)
            delta = -delta;
        if (delta <= 0) {
            actor->base.stepDone = 1;
            actor->base.body.direction =
                (SceneActorTurn_Cardinal(actor->base.body.direction) << 6) - 0x40;
            SceneActorAnimation_SelectDirectionalEntry((void *)actor, DOG_ANIM_STAND);
            if (SceneActorTurn_Flags(motionFlags, 0x400)) {
                SceneActorChase_SetState(actor, 3, 1, 0);
                SceneActorChase_SetControl(actor, group->turnControl, 0x1B);
            }
        } else {
            SceneActorChase_SetControl(actor, actor->base.onEntry, 2);
        }
    }
}

void Dog_OnHidden(void)
{
}

s32 Mod(s32, s32);

void Dog_UpdateGetUp(struct ChaseActor *actor, s32 frame);

void Dog_UpdateDowned(struct ChaseActor *actor, s32 frame)
{
    struct SceneActorChaseGroup *group = &actor->group;
    u32 mask;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        u32 test;
        SceneActorAnimation_SelectDirectionalEntry((u8 *)actor, DOG_ANIM_DOWNED);
        test = 2;
        test &= actor->base.motionFlags;
        if (test == 0) {
            test = 1;
            test |= actor->base.motionFlags;
            actor->base.motionFlags = test;
        }
    }
    if (Mod(frame, 60) == 0)
        SceneActorAttachment_ReplaceResponseSlot(actor, 2, 0, actor->base.category);
    if ((s16)group->field5C6 <= 0) {
        mask = 0x1000;
        if ((actor->base.statusFlags & mask) == 0)
            SceneActorChase_SetControl(actor, Dog_UpdateGetUp, DOG_CONTROL_DOWNED_GET_UP);
    }
}

void Dog_UpdateGetUp(struct ChaseActor *actor, s32 frame)
{
    if (SceneActorReaction_TakePrepared(actor)) {
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, DOG_ANIM_GET_UP);
        SceneActorChase_ClearBits(&actor->base.motionFlags, 1);
    }
    if (frame == 40)
        SceneActorChase_SetReactionFlags(actor, 0x10);
    if (actor->base.restart && frame > 120)
        actor->base.stepDone = 1;
}

// confidence=low: animation 11 is the route-arrival reaction selected by Dog_RouteToMarkedPosition.

void Dog_UpdateAlertPose(struct ChaseActor *actor)
{
    u16 saved;
    if (SceneActorReaction_TakePrepared(actor)) {
        SceneActorAnimation_SelectDirectionalEntry(actor, DOG_ANIM_ALERT);
        actor->base.restart = 0;
    }
    saved = actor->base.animationDurationScale;
    {
        u32 mask = 0x80;
        if (actor->base.motionFlags & mask) {
            actor->base.animationDurationScale = Div(0x40, 3);
        }
    }

    SceneActorTurn_ApplyDuration(actor, &actor->base.motionFlags);
    actor->base.animationDurationScale = saved;
    if (actor->base.restart) {
        actor->base.stepDone = 1;
    }
}

// confidence=low: animation completion resumes group movement or idle.

void Dog_ResumeAfterReaction(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group;
    if (SceneActorReaction_TakePrepared(actor)) {
        SceneActorAnimation_SelectDirectionalEntry(actor, DOG_ANIM_ALERT);
        actor->base.restart = 0;
    }
    if (!actor->base.restart) {
        return;
    }
    group = &actor->group;
    actor->base.stepDone = 1;
    if (SceneActorChase_QueryMotionFlags(actor, 0x80)) {
        struct SceneActorBody *body = &actor->base.body;
        const struct ChaseRouteProbe *route = group->route;
        SceneActor_FacePositionXZ(body, route->destination.x, route->destination.z);
        SceneActorAnimation_SelectDirectionalEntry(actor, DOG_ANIM_STAND);
        SceneActorChase_SetControl(actor, group->common.gate.control, 0x1A);
        SceneActorChase_SetBehavior(actor, DOG_ACTION_CONTACT_ROUTE);
        SceneActorChase_GroupSetFlags(&actor->group, 4);
        actor->base.animationDurationScale = 0x20;
    } else {
        SceneActorAnimation_SelectDirectionalEntry(actor, DOG_ANIM_STAND);
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0x10);
        SceneActorChase_SetBehavior(actor, DOG_ACTION_ROUTE_COMPLETION);
        actor->base.behaviorFlags |= 0x10;
    }
}

/* This class's own copies of the shared chase inlines it compiles differently. */

static inline s32 Dog_MapWidth(struct EngineMap *map)
{
    return ((struct SceneActorChaseTerrainGrid *)map->cells)->width;
}

static inline void Dog_CellCenter(s32 cell, struct ContactPosition *position)
{
    s32 x = Mod(cell, Dog_MapWidth(SceneActorChase_CurrentMap()));
    s32 z = Div(cell, Dog_MapWidth(SceneActorChase_CurrentMap()));
    position->x = SceneActorChase_CellCenterCoordinate(x);
    {
        u32 attributes = SceneActorChase_CellProperties(cell)->attributes;
        u32 height = 15;
        height &= attributes;
        position->y = SceneActorChase_TerrainLevelHeight(height);
    }
    position->z = SceneActorChase_CellCenterCoordinate(z);
}

static inline u8 Dog_Arrive(void *obj)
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
        SceneActorChase_SetBehavior(actor, 12);
    } else {
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        SceneActorChase_SetBehavior(actor, 5);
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
reroute: {
    Dog_CellCenter(cell, &target);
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

static inline s32 Dog_ReadSecondaryZ(const struct ChaseActor *a)
{
    return a->base.secondaryMotion.z;
}

static inline s32 Dog_ReadDesiredX(const struct ChaseActor *a)
{
    return a->base.reactionStart.x;
}

static inline s32 Dog_ReadDesiredZ(const struct ChaseActor *a)
{
    return a->base.reactionStart.z;
}

static inline s32 Dog_ScaleMagnitude(s32 value, u32 shift)
{
    return value >> shift;
}

static inline s32 Dog_QuarterDisplacement(const s32 *value)
{
    if (*value >= 0)
        return Dog_ScaleMagnitude(*value, 2);
    return -Dog_ScaleMagnitude(-*value, 2);
}

static inline u8 Dog_DisplacementStopped(s32 x, s32 z)
{
    if (!x && !z)
        return 1;
    return 0;
}

static inline s32 Dog_ReadDisplacementAxis(s32 desired, s16 *current, s16 **field)
{
    s32 difference = desired - *current;
    *field = current;
    return Dog_QuarterDisplacement(&difference);
}

static inline s32 Dog_ClampAxis(s32 value, s32 limit)
{
    if (value > limit)
        return limit;
    if (value < -limit)
        return -limit;
    return value;
}

/* Ease the contact displacement before resuming pursuit or the home route. */

void Dog_UpdateContactRecovery(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group;
    s16 *x, *z;
    s32 dx, dz;
    if (SceneActorReaction_TakePrepared(actor)) {
        u16 *flags;
        u32 mask;
        s32 value = actor->base.secondaryMotion.x;
        actor->base.secondaryMotion.x = Dog_QuarterDisplacement(&value);
        {
            s32 value = Dog_ReadSecondaryZ(actor);
            actor->base.secondaryMotion.z = Dog_QuarterDisplacement(&value);
        }
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, DOG_ANIM_KNOCKBACK);
        mask = 0x20;
        flags = &actor->base.motionFlags;
        mask |= *flags;
        mask &= ~0x100;
        *flags = mask;
    }
    {
        u32 mask = 0x10000;
        actor->base.statusFlags |= mask;
    }
    dx = Dog_ReadDisplacementAxis(Dog_ReadDesiredX(actor), &actor->base.reactionEnd.x, &x);
    dz = Dog_ReadDisplacementAxis(Dog_ReadDesiredZ(actor), &actor->base.reactionEnd.z, &z);
    dx = Dog_ClampAxis(dx, 200);
    dz = Dog_ClampAxis(dz, 200);
    actor->base.body.motion.x += dx;
    actor->base.body.motion.z += dz;
    *x += dx;
    *z += dz;
    if (Dog_DisplacementStopped(dx, dz) && actor->base.restart) {
        group = &actor->group;
        actor->base.stepDone = 1;
        SceneActorChase_ClearMotionFlagComponent(actor, 0x20);
        if (actor->base.hitReactionFlags & 0x80000) {
            SceneActorChase_SetReactionFlags(actor, 2);
            return;
        }
        if (SceneActorChase_QueryMotionFlagComponent(actor, 0x80)) {
            SceneActorChase_SetActorFlags(actor, 0x80);
            SceneActorChase_TrackPlayer(actor);
            if (!Dog_Arrive(actor)) {
                if (!SceneActorChase_TryRoute(actor, group->route, &actor->base.body.position,
                                              &actor->base.tracking.target->position)) {
                    Callback_InvokeActor(actor, group->fallback);
                    return;
                }
            }
            SceneActorChase_SetFlagComponent(
                (struct SceneActorChaseFlags16 *)&group->common.gate.flags, 4);
            SceneActorChase_SetControl(actor, group->common.gate.control, 0x1A);
            SceneActorChase_SetBehavior(actor, DOG_ACTION_CONTACT_ROUTE);
            return;
        }
        SceneActorChase_TrackPlayer(actor);
        SceneActorChase_SetActorFlags(actor, 0x10);
        group->destination->pad = 0;
        if (!Dog_Arrive(actor)) {
            if (!SceneActorChase_TryRoute(actor, group->route, &actor->base.body.position,
                                          &actor->base.tracking.target->position)) {
                Callback_InvokeActor(actor, group->fallback);
                return;
            }
        }
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        SceneActorChase_SetBehavior(actor, DOG_ACTION_ROUTE_COMPLETION);
        actor->base.animationDurationScale = 16;
        return;
    }
    SceneActorChase_SetActorFlags(actor, 0x2000);
}

void Dog_SpawnBreathMote(void *, u32);

void Dog_UpdateBreathBlast(struct ChaseActor *a, u32 frame);

/* The breath, first part: 30 frames of motes in front of the mouth. */
void Dog_UpdateBreathCharge(struct ChaseActor *actor, s32 frame)
{
    union SceneActorRegistryPackedPosition mouth;
    if (SceneActorReaction_TakePrepared(actor))
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, DOG_ANIM_BREATH);
    {
        struct DisplaySequenceState *sequence =
            &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence;
        sequence->index = 0;
        sequence = &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence;
        sequence->elapsed = 0;
    }
    if (Mod(frame, 4) == 0) {
        s32 direction = ((actor->base.body.direction + 32) & 255) >> 6;
        mouth.position = actor->base.body.position;
        switch (direction) {
            case 0:
                mouth.packed.x += 128;
                break;
            case 1:
                mouth.packed.z += 128;
                break;
            case 2:
                mouth.packed.x -= 160;
                break;
            case 3:
                mouth.packed.z -= 128;
                break;
        }
        Dog_SpawnBreathMote(&mouth, actor->base.paletteOffset);
    }
    if (frame > 30) {
        SceneActorChase_SetControl(actor, Dog_UpdateBreathBlast, DOG_CONTROL_BREATH_BLAST);
    }
}

void FeatherEffectPool_CreateDirectional(struct ContactPosition *, u32, u32, u32);

/* The breath itself: the directional blast effect, sound 0x3A5, and the attack collider live
 * on frames 13 to 23. */
void Dog_UpdateBreathBlast(struct ChaseActor *actor, u32 frame)
{
    struct Dog *context = actor->base.context;
    if (SceneActorReaction_TakePrepared(actor)) {
        u32 variant, palette;
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, DOG_ANIM_BREATH);
        palette = actor->base.paletteOffset;
        variant = palette == DOG_VARIANT_ICE_DOG;
        FeatherEffectPool_CreateDirectional(&actor->base.body.position, actor->base.body.direction,
                                            0, variant);
        Sound_PlaySong(0x3A5);
    }
    if (frame >= 13 && frame <= 23)
        Collider_Refresh(&context->collider);
    if (actor->base.restart)
        actor->base.stepDone = 1;
}

void Dog_LeapTowardTarget(struct ChaseActor *actor);

void Dog_UpdateLeapWindup(struct ChaseActor *actor)
{
    struct Dog *context = actor->base.context;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        SceneActorAnimation_SelectDirectionalEntry(actor, DOG_ANIM_LEAP_WINDUP);
        context->leapTarget = actor->base.tracking.target->position;
    }
    if (actor->base.restart)
        SceneActorChase_SetControl(actor, Dog_LeapTowardTarget, DOG_CONTROL_LEAP);
}

/* Dog_LeapTowardTarget: on entry turns the leap velocity toward the context's target position (snapping to it within 16, else turning 16 at a time) and plays sound 0x3A4; halves the velocity while the motion's bit 0 is set, and hands over to the landing reaction (kind 0x24) when flags2D0 & 0x10 (provisional name) */

void Dog_UpdateLeapLanding(struct ChaseActor *actor);

static inline void Dog_SetPlanarVelocity(struct ContactPosition *out, u32 angle, s32 speed)
{
    out->x = Math_ShiftTowardZero(gSineTable[(angle + 0x40) & 0xFF] * speed, 12);
    out->y = 0;
    out->z = Math_ShiftTowardZero(gSineTable[angle & 0xFF] * speed, 12);
}

void Dog_LeapTowardTarget(struct ChaseActor *actor)
{
    struct Dog *context = actor->base.context;
    struct ContactPosition velocity;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        s32 angle, facing, turn;
        context = actor->base.context;
        Chase_Delta(&velocity, &actor->base.body.position, &context->leapTarget);
        angle = Math_Atan2(velocity.x, velocity.z);
        facing = ((actor->base.body.direction + 0x20) & 0xFF) >> 6 << 6;
        turn = angle - facing;
        if (turn > 0x80)
            turn -= 0x100;
        else if (turn < -0x80)
            turn += 0x100;
        if ((turn < 0 ? -turn : turn) <= 0xF)
            Dog_SetPlanarVelocity(&velocity, angle, 24);
        else if (turn > 0)
            Dog_SetPlanarVelocity(&velocity, (facing + 0x10) & 0xFF, 24);
        else
            Dog_SetPlanarVelocity(&velocity, (facing + 0xEF) & 0xFF, 24);
        actor->base.secondaryMotion.x = velocity.x;
        actor->base.secondaryMotion.y = 0x20;
        actor->base.secondaryMotion.z = velocity.z;
        Sound_PlaySong(0x3A4);
    }
    Collider_Refresh(&context->collider);
    if (*(u8 *)actor->base.body.movementProbe & 1) {
        actor->base.secondaryMotion.x = Math_ShiftTowardZero(actor->base.secondaryMotion.x, 1);
        actor->base.secondaryMotion.z = Math_ShiftTowardZero(actor->base.secondaryMotion.z, 1);
    }
    SceneActorAnimation_SelectDirectionalEntry(&actor->base, DOG_ANIM_LEAP);
    SceneActorChase_SetActorFlags(actor, 0x2000);
    {
        u32 mask = 0x10;
        if (actor->base.statusFlags & mask) {
            SceneActorChase_SetControl(actor, Dog_UpdateLeapLanding, DOG_CONTROL_LEAP_LANDING);
        }
    }
}

void Dog_UpdateLeapLanding(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered))
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, DOG_ANIM_LEAP_LANDING);
    if (actor->base.restart)
        actor->base.stepDone = 1;
}

void Dog_UpdateRun(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered))
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, DOG_ANIM_RUN);
    if (actor->base.restart)
        actor->base.stepDone = 1;
}

static inline void Dog_ResetAnimation(struct ChaseActor *actor, u32 state, u32 phase)
{
    actor->base.state = state;
    actor->base.phase = phase;
    actor->base.behavior = 0;
    actor->base.stateTimer = 0;
    actor->base.stateEntered = 1;
}

void Dog_UpdateTurnSequence(struct ChaseActor *actor, s32 frame)
{
    struct SceneActorChaseGroup *group = &actor->group;
    if (SceneActorReaction_TakePrepared(actor)) {
        SceneActorAnimation_SelectDirectionalEntry((void *)actor, DOG_ANIM_STAND);
        SceneActorChase_SetMotionFlags(actor, 0x400);
        actor->base.animationDurationScale = 32;
    }
    if (group->turn.turnsRemaining > 0) {
        if (frame > 20) {
            /* data holds the entry control, then the random table. */
            const void *data;
            Dog_ResetAnimation(actor, 3, 1);
            data = actor->base.onEntry;
            SceneActorChase_SetControl(actor, (void *)data, 2);
            if (group->turn.turnsRemaining == 1) {
                actor->base.nextDirection = ((group->turn.savedDirection >> 5) + 3) & 7;
            } else {
                s32 prior = actor->base.body.direction;
                s32 tries = 0;
                u32 *randomIndex;
                u32 wrap, mask;
                s32 choice;
                data = gRandomTable;
                randomIndex = &gRandomIndex;
                wrap = 1023;
                mask = 3;
                for (;;) {
                    u32 index = (*randomIndex + 1) & wrap;
                    s32 next;
                    *randomIndex = index;
                    next = (((const u16 *)data)[index] & mask) << 6;
                    if (next != prior) {
                        choice = next;
                        break;
                    }
                    if (++tries > 3) {
                        choice = prior;
                        break;
                    }
                }
                actor->base.nextDirection = ((choice >> 5) + 3) & 7;
            }
            group->turn.turnsRemaining--;
        }
    } else {
        group->turn.turnsRemaining |= -1;
        if (frame > 6) {
            struct SceneActorChaseSavedControl *saved = &group->response.saved;
            u32 kind = saved->kind;
            void *control = saved->control;
            u32 state, phase, behavior;
            SceneActorChase_SetControl(actor, control, kind);
            state = saved->state;
            phase = saved->phase;
            behavior = saved->behavior;
            actor->base.state = state;
            actor->base.phase = phase;
            actor->base.behavior = behavior;
            actor->base.stateTimer = 0;
            actor->base.stateEntered = 1;
            {
                u16 *flags = &actor->base.motionFlags;
                u32 mask = ~0x400;
                *flags = mask & *flags;
            }
        }
    }
}

void Dog_OnSecondaryReactionCleanup(void)
{
}

#define SceneActorMotion_IsVariantTimerReady Dog_IsAttackReady

s32 Nav_IsPositionInMesh(void *, struct ContactPosition *, struct ContactPosition *);

s32 Terrain_ApplyBlocked(void *, struct ContactPosition *, struct ContactPosition *);

void Dog_WaitUntilAttackReady(struct ChaseActor *actor)
{
    struct Dog *context = actor->base.context;
    if (!SceneActorReaction_TakePrepared(actor)) {
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, DOG_ANIM_ALERT);
        if (Dog_IsAttackReady(actor)) {
            struct SceneActorChaseGroup *group = &actor->group;
            SceneActorAnimation_SelectDirectionalEntry(&actor->base, DOG_ANIM_STAND);
            if (!SceneActorChase_TryRoute(actor, actor->group.route, &actor->base.body.position,
                                          &actor->base.tracking.target->position))
                Callback_InvokeActor(actor, group->fallback);
            else {
                u32 *flags = &context->flags;
                s32 mask = ~DOG_FLAG_RETREAT_DONE;
                *flags &= mask;
                Chase_SetBehavior(actor, DOG_ACTION_RETREAT);
            }
        }
    }
}

void Dog_UpdateRetreatRun(struct ChaseActor *actor)
{
    u32 *flags;
    struct Dog *context = actor->base.context;
    if (!SceneActorReaction_TakePrepared(actor)) {
        if (TestContext(context, DOG_FLAG_RETREAT_DONE, &flags)) {
            if (actor->base.tracking.distance > context->chaseRangeSquared) {
                Chase_SetBehavior(actor, DOG_ACTION_TURN_TO_TARGET);
                actor->base.nextDirection =
                    (Math_ShiftTowardZero(actor->base.tracking.heading, 5) + 3) & 7;
            } else {
                s32 mask = ~DOG_FLAG_RETREAT_DONE;
                *flags &= mask;
                if (context->retreatCount <= 3) {
                    if ((u8)Dog_SelectRetreatDirection(actor, actor->base.body.direction))
                        Chase_SetBehavior(actor, DOG_ACTION_RETREAT);
                } else {
                    Chase_SetBehavior(actor, DOG_ACTION_TURN_TO_TARGET);
                    actor->base.nextDirection =
                        (Math_ShiftTowardZero(actor->base.tracking.heading, 5) + 3) & 7;
                }
            }
        } else
            SceneActorAnimation_SelectDirectionalEntry(&actor->base, DOG_ANIM_WALK);
    }
}

/* Dog_UpdateDefeat: on entry faces forward, releases attachments, plays the category sound and clears the defeat flags; once field2B3 is set either completes the defeat at once (flags2CC & 0x400: scripts, event flag, idle, hide) or hands over to the blink-out (Dog_UpdateDefeatBlink, kind 0x27) (provisional name) */

void *Bestiary_GetEntryForActor(u32, u32);

void Bestiary_UnlockEntry(void *);

u8 Sprite_BlinkUntilExpired(void *, s32, s32, s32);

void SceneActorEffects_AdvanceSteps(void *, u32);

void SceneActorPlacement_PlayCategoryEventSound(struct ChaseActor *);

void Dog_UpdateDefeatBlink(struct ChaseActor *, s32);

void SceneActorMovement_UpdateAirborne(struct ChaseActor *);

void SceneActorMovement_UpdateHeight(struct ChaseActor *);

void Dog_RunDropScript(struct RoomActor *actor);

void Dog_UpdateDefeat(struct ChaseActor *actor)
{
    s32 values[8];
    struct ScriptUtilityArguments arguments;
    u16 script;
    u16 *flags;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        SceneActorAnimation_SelectDirectionalEntry((void *)actor, DOG_ANIM_DEFEAT);
        actor->base.restart = 0;
        SceneActorAttachment_ReplaceResponseSlot(actor, 0, 127, 0);
        SceneActorAttachment_ReplaceResponseSlot(actor, 1, 127, 0);
        SceneActorAttachment_ReplaceResponseSlot(actor, 3, 127, 0);
        SceneActorEffects_AdvanceSteps(actor, 4);
        SceneActorPlacement_PlayCategoryEventSound(actor);
        {
            struct SceneActorRegistryControl *control = &actor->group.common.control;
            u32 *field;
            u32 mask;
            field = &actor->base.behaviorFlags;
            mask = ~0x141C0;
            *field &= mask;
            control->targetId = 0;
            control->field14 = 0;
            control->timer = 0;
        }
        actor->base.colliderA.flags |= 4;
    }
    SceneActorTerrain_ClearCollisionTimers((void *)actor);
    SceneActorMovement_UpdateAirborne(actor);
    SceneActorMovement_UpdateHeight(actor);
    if (!actor->base.restart)
        return;
    {
        u32 mask = 0x400;
        if (actor->base.behaviorFlags & mask) {
            actor->base.stepDone = 1;
            Dog_RunDropScript(actor);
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
            {
                u32 mask = 0x4000;
                u16 value = actor->base.motionFlags;
                u16 test = value & mask;
                flags = &actor->base.motionFlags;
                if (!test && (u32)(actor->base.category - 11) > 2)
                    Bestiary_UnlockEntry(
                        Bestiary_GetEntryForActor(actor->base.category, actor->base.paletteOffset));
            }

            if (!(SceneActorChase_FlagComponentBits((void *)flags, 0x4000))) {
                SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
                SceneActorChase_SetState(actor, 1, 0, 2);
            }
            ActorShadow_Disable(&actor->base.shadow);
            ActorStatus_SetDrawableFlags(actor, 1);
        } else {
            SceneActorChase_SetControl(actor, Dog_UpdateDefeatBlink, DOG_CONTROL_DEFEAT_BLINK);
        }
    }
}

// confidence=low: finishes the blink, runs defeat scripts and hides the drawable and shadow.

/* Dog_UpdateDefeatBlink: keeps terrain timers and height updated while the drawable blinks (shadow follows visibility); when the blink expires runs the context and defeat scripts, sets the defeat event flag, goes idle unless flags2D4 & 0x4000, and hides the drawable and shadow (provisional name) */

void Dog_UpdateDefeatBlink(struct ChaseActor *actor, s32 frame)
{
    s32 values[8];
    struct ScriptUtilityArguments arguments;
    u16 script;
    u16 *flags;
    SceneActorTerrain_ClearCollisionTimers((void *)actor);
    SceneActorMovement_UpdateAirborne(actor);
    SceneActorMovement_UpdateHeight(actor);
    if (Sprite_BlinkUntilExpired(actor->base.drawable, frame, 10, 30)) {
        actor->base.stepDone = 1;
        Dog_RunDropScript(actor);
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
        {
            u32 mask = 0x4000;
            u16 value = actor->base.motionFlags;
            u16 test = value & mask;
            flags = &actor->base.motionFlags;
            if (!test && (u32)(actor->base.category - 11) > 2)
                Bestiary_UnlockEntry(
                    Bestiary_GetEntryForActor(actor->base.category, actor->base.paletteOffset));
        }

        if (!(SceneActorChase_FlagComponentBits((void *)flags, 0x4000))) {
            SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
            SceneActorChase_SetState(actor, 1, 0, 2);
        }
        ActorShadow_Disable(actor->base.shadow);
        ActorStatus_SetDrawableFlags(actor, 1);
    } else if (SceneActorVisibility_IsHidden(actor))
        ActorShadow_Disable(actor->base.shadow);
    else
        ActorShadow_Enable(actor->base.shadow);
}

/* This class's own copies of the shared chase inlines it compiles differently. */

/* React to contact, pursue the target, or select a delayed cardinal turn. */

s32 Dog_ChooseReactionBehavior(struct ChaseActor *actor)
{
    struct Dog *context = actor->base.context;
    struct SceneActorChaseGroup *group = &actor->group;
    if (actor->base.reactionSoundVariant == 0)
        Sound_PlaySong(0x211);
    else
        Sound_PlaySong(0x13E);
    if (SceneActorChase_QueryMotionFlags(actor, 0x8002)) {
        SceneActorChase_ClearMotionFlags(actor, 0x20);
        return 0;
    }
    if (actor->base.hitReactionFlags & 0xC0000) {
        SceneActorChase_SetControl(actor, actor->base.onReaction, 18);
        SceneActorChase_SetState(actor, 3, 0, 0);
        SceneActorChase_ClearWordFlags(&actor->base.statusFlags, 0x1000000);
        SceneActorChase_ClearWordFlags(&context->flags, DOG_FLAG_RETREATING);
        return 1;
    }
    SceneActorChase_ClearMotionFlags(actor, 0x20);
    if (SceneActorChase_QueryMotionFlags(actor, 0x100) || actor->base.hitLockTimer)
        return 0;
    if (SceneActorChase_QueryMotionFlags(actor, 0x80)) {
        SceneActorChase_BeginContactAnimation(actor);
        if (!actor->base.tracking.target)
            return 0;
        SceneActorChase_SetActorFlags(actor, 0x80);
        SceneActorChase_SetFlagComponent((void *)&group->common.gate.flags, 4);
        SceneActorChase_TrackPlayer(actor);
        if (Dog_IsAttackReady(actor)) {
            if (!Dog_Arrive(actor)) {
                if (!SceneActorChase_TryRoute(actor, group->route, &actor->base.body.position,
                                              &actor->base.tracking.target->position)) {
                    Callback_InvokeActor(actor, group->fallback);
                    return 0;
                }
            }
            SceneActorChase_SetControl(actor, group->common.gate.control, 26);
            SceneActorChase_SetBehavior(actor, DOG_ACTION_CONTACT_ROUTE);
            return 1;
        }
        if (context->turnDelay)
            return 1;
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
        SceneActorChase_SetBehavior(actor, DOG_ACTION_TURN_THEN_RETREAT);
        actor->base.nextDirection =
            ((Math_ShiftTowardZero((actor->base.tracking.heading + 0xA0) & 255, 5)) + 3) & 7;
        {
            s32 direction = actor->base.body.direction;
            actor->base.body.direction = (((direction + 0xA0) & 255) >> 6) << 6;
            context->turnDelay = 90;
            if ((u8)Dog_SelectRetreatDirection(actor, direction))
                return 1;
            return 0;
        }
    } else {
        SceneActorChase_BeginContactAnimation(actor);
        if (!actor->base.tracking.target)
            return 0;
        SceneActorChase_TrackPlayer(actor);
        SceneActorChase_SetActorFlags(actor, 16);
        group->destination->pad = 0;
        if (!Dog_Arrive(actor)) {
            if (!SceneActorChase_TryRoute(actor, group->route, &actor->base.body.position,
                                          &actor->base.tracking.target->position)) {
                Callback_InvokeActor(actor, group->fallback);
                return 0;
            }
        }
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        SceneActorChase_SetBehavior(actor, DOG_ACTION_ROUTE_COMPLETION);
        actor->base.animationDurationScale = 16;
        return 1;
    }
}

void Dog_UpdateAlertPose(struct ChaseActor *a);

void Dog_ReactToFoundTarget(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        SceneActorChase_SetControl(actor, Dog_UpdateAlertPose, DOG_CONTROL_ALERT_POSE);
        SceneActorChase_StartFindReaction(actor);
    }
    if (actor->base.stepDone)
        Dog_SelectTargetAction(actor);
    else
        actor->base.stateTimer++;
}

/* Queue pursuit, a home route, or the short waiting response after the delay. */

void Dog_WaitAfterLosingTarget(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group;
    SceneActorControl_TakeStateEntry(actor);
    if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque))
        return;
    if ((u8)SceneActorReaction_BeginContactResponse(actor))
        return;
    if (!((s32)actor->base.stateTimer <= 60)) {
        group = &actor->group;
        SceneActorAttachment_ReplaceResponseSlot(actor, 0, 2, actor->base.category);
        SceneActorChase_SetState(actor, 3, 1, 0);
        SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAfterDelay, 14);
        if (SceneActorChase_MotionFlags(actor, 0x80)) {
            SceneActorDelay_Prepare(&group->response, group->common.gate.control, 12, 30);
            SceneActorChase_Arrive(actor);
        } else if (SceneActorTurn_ActorFlags(actor, 0x10)) {
            SceneActorDelay_Prepare(&group->response, actor->base.onAlternateEntry, 7, 30);
            SceneActorChase_SnapToRoute(group->destination, &group->homeRoute);
            if (!SceneActorChase_TryRoute(actor, group->route, &actor->base.body.position,
                                          group->destination)) {
                SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0);
                SceneActorChase_SetState(actor, 3, 0, 0);
            } else
                group->destination->pad = 1;
        } else {
            SceneActorDelay_Prepare(&group->response, actor->base.onAlternateEntry, 2, 30);
            actor->base.animationDurationScale = 64;
        }
        return;
    }
    actor->base.stateTimer++;
}

static void *sDogAlertHandlers[] = {
    Dog_ReactToFoundTarget,
    Dog_WaitAfterLosingTarget,
};

void Dog_InstallAlertTable(struct ChaseActor *actor)
{
    actor->base.alertCallbacks = sDogAlertHandlers;
}

void Dog_SelectRunProfile(struct ChaseActor *actor);

void Dog_TickRushTimer(struct ChaseActor *actor);

s32 Dog_PrepareFrame(void *p)
{
    Dog_SelectRunProfile(p);
    Dog_TickRushTimer(p);
    return 1;
}

void Dog_UpdateCollisionBounds(struct ChaseActor *a);

void Dog_TickTurnDelay(struct Dog *dog);

s32 Dog_FinishFrame(void *p)
{
    Dog_UpdateCollisionBounds(p);
    Dog_TickAttackCooldowns(p);
    Dog_UpdateActionCooldown(p);
    Dog_TickTurnDelay(p);
    return 1;
}

void Dog_UpdateLeapWindup(struct ChaseActor *actor);

static inline void Dog_ClearAttackFlags(struct Dog *ctx, u32 bits)
{
    SceneActorChase_AndWordFlags(&ctx->flags, ~bits);
}

void Dog_UpdateLeapAttack(struct ChaseActor *actor)
{
    struct Dog *context = actor->base.context;
    if (SceneActorControl_TakeStateEntry(actor)) {
        SceneActorChase_AndWordFlags(&context->flags, ~DOG_FLAG_RETREATING);
        SceneActorReaction_EnableMotionFlags(0x100, &actor->base.motionFlags);
        SceneActorChase_SetControl(actor, Dog_UpdateLeapWindup, DOG_CONTROL_LEAP_WINDUP);
        Dog_ClearAttackFlags(actor->base.context, DOG_FLAG_BREATH);
        {
            void *collider = &context->collider;
            u32 damage = actor->base.attacks.power[1];
            u32 response = actor->base.attacks.knockback[1];
            u32 power = actor->base.attacks.attributes[1];
            u32 extra = actor->base.attacks.invincibilityFrames[1];
            Collider_SetAttackProperties(collider, damage, response, 0, power, extra);
        }
        context->retreatCount = 0;
        context->leapCooldown = context->leapCooldownFrames;
    }
    if (actor->base.stepDone) {
        context->leapCooldown = context->leapCooldownFrames;
        {
            u16 *flags = &actor->base.motionFlags;
            u32 mask = ~0x100;
            *flags = mask & *flags;
        }
        Dog_SelectRetreatOrChase(actor);
    } else
        actor->base.stateTimer++;
}

void Dog_UpdateBreathCharge(struct ChaseActor *a, s32 frame);

static inline void Dog_SetContextFlags(struct Dog *context, u32 mask)
{
    context->flags |= mask;
}

void Dog_UpdateBreathAttack(struct ChaseActor *actor)
{
    struct Dog *context = actor->base.context;
    if (SceneActorControl_TakeStateEntry(actor)) {
        SceneActorChase_AndWordFlags(&context->flags, ~DOG_FLAG_RETREATING);
        SceneActorReaction_EnableMotionFlags(0x100, &actor->base.motionFlags);
        SceneActorChase_SetControl(actor, Dog_UpdateBreathCharge, DOG_CONTROL_BREATH_CHARGE);
        Dog_SetContextFlags(actor->base.context, DOG_FLAG_BREATH);
        {
            void *collider = &context->collider;
            u32 damage = actor->base.attacks.power[2];
            u32 response = actor->base.attacks.knockback[2];
            u32 power = actor->base.attacks.attributes[2];
            u32 extra = actor->base.attacks.invincibilityFrames[2];
            Collider_SetAttackProperties(collider, damage, response, 0, power, extra);
        }
        context->retreatCount = 0;
    }
    if (actor->base.stepDone) {
        context->breathCooldown = context->breathCooldownFrames;
        {
            u16 *flags = &actor->base.motionFlags;
            u32 mask = ~0x100;
            *flags = mask & *flags;
        }
        Dog_SelectRetreatOrChase(actor);
    } else
        actor->base.stateTimer++;
}

static void *sDogBehaviorHandlers[] = {
    Dog_UpdateLeapAttack,
    Dog_UpdateBreathAttack,
};

void Dog_InstallAttackTable(struct ChaseActor *actor)
{
    actor->base.behaviorCallbacks = sDogBehaviorHandlers;
}

// confidence=low: tracks player zero and switches from the chase animation to a bite in range.

/* Dog_RushPlayer: on entry starts the chase animation (kind 0x28); bites when a bite frame of the run cycle ends with player 0 in range (records the player's position, extends the chase timer), otherwise once the control finishes either follows the group's chase (flags2D4 & 0x80) or routes back to its route point (provisional name) */

void Dog_UpdateRun(struct ChaseActor *actor);

u8 SceneActorReaction_BeginContactResponse(struct ChaseActor *);

void Dog_RushPlayer(struct ChaseActor *actor)
{
    struct Dog *context = actor->base.context;
    struct SceneActorChaseGroup *group = &actor->group;
    struct ContactPosition target;
    if (Chase_TakeArrived(actor))
        SceneActorChase_SetControl(actor, Dog_UpdateRun, DOG_CONTROL_RUN);
    if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque))
        return;
    if (SceneActorReaction_BeginContactResponse(actor))
        return;
    {
        struct DisplaySequenceState *anim;
        s32 distance;
        Chase_Delta(&target, &actor->base.body.position,
                    &((struct SceneActorChasePlayer *)gPlayers[0])->target.position);
        distance = target.x * target.x + target.z * target.z;
        anim = &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence;
        if ((anim->index == 6 || anim->index == 0xC || anim->index == 0x13 ||
             anim->index == 0x19) &&
            anim->elapsed == anim->duration - 1 && distance < context->rushLeapRangeSquared) {
            SceneActorAttachment_ReplaceResponseSlot(actor, 0, 1, actor->base.category);
            Chase_SetBehavior(actor, DOG_ACTION_ROUTE_TO_MARK);
            context->leapTarget = ((struct SceneActorChasePlayer *)gPlayers[0])->target.position;
            {
                u32 chasing = 0x80;
                if (actor->base.motionFlags & chasing) {
                    actor->group.common.gate.counter += 0x12C;
                    if (actor->group.common.gate.counter > actor->group.common.gate.duration)
                        actor->group.common.gate.counter = actor->group.common.gate.duration;
                }
            }
            return;
        }
    }
    if (actor->base.stepDone) {
        if (SceneActorChase_QueryMotionFlags(actor, 0x80)) {
            Chase_SetBehavior(actor, DOG_ACTION_CONTACT_ROUTE);
            SceneActorChase_SetControl(actor, group->common.gate.control, 0x1A);
            SceneActorChase_GroupSetFlags(group, 4);
            return;
        }
        Chase_SnapToRoute(&target, (u8 *)&group->homeRoute);
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        Chase_SetBehavior(actor, DOG_ACTION_ROUTE_ADVANCE);
        if (!Chase_TryRoute(actor, group->route, &actor->base.body.position, &target))
            Callback_InvokeActor(actor, group->fallback);
    } else
        actor->base.stateTimer++;
}

// confidence=low: retained provisional behavior name from caller and state-transition evidence.

// confidence=low: resumes group chase or the saved route after arrival.

static inline u32 Dog_SetMotionBits(struct ChaseActor *actor, s32 mask)
{
    struct ChaseFlags40 *flags = (void *)&actor->base.motionFlags;
    flags->bits |= mask;
    return Chase_MotionFlags(actor, 0x80);
}

void Dog_RouteToMarkedPosition(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    struct Dog *context = actor->base.context;
    if (Chase_TakeArrived(actor))
        SceneActorChase_SetControl(actor, Dog_UpdateAlertPose, DOG_CONTROL_ALERT_POSE);
    if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque))
        return;
    if (SceneActorReaction_BeginContactResponse(actor))
        return;
    if (actor->base.stepDone) {
        if (!Chase_TryRoute(actor, group->route, &actor->base.body.position,
                            &context->leapTarget)) {
            Callback_InvokeActor(actor, group->fallback);
            return;
        }
        if (Dog_SetMotionBits(actor, 0x200)) {
            Chase_SetBehavior(actor, DOG_ACTION_CONTACT_ROUTE);
            SceneActorChase_SetControl(actor, group->common.gate.control, 0x1A);
            SceneActorChase_GroupSetFlags(group, 4);
        } else {
            Chase_SnapToRoute(group->destination, (u8 *)&group->homeRoute);
            group->destination->pad = 0;
            SceneActorChase_SetActorFlags(actor, 0x10);
            SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
            Chase_SetBehavior(actor, DOG_ACTION_ROUTE_COMPLETION);
            actor->base.animationDurationScale = 0x20;
        }
    } else
        actor->base.stateTimer++;
}

/* This class's own copies of the shared chase inlines it compiles differently. */

/* Re-arm the saved controller, then resume the delayed pursuit route. */

void Dog_BeginDelayedRouteRecovery(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    if (SceneActorControl_TakeStateEntry(actor)) {
        SceneActorChase_SetControl(actor, actor->base.onStanding, 0);
        SceneActorChase_ClearWordFlags(&actor->base.behaviorFlags, 0x80);
        SceneActorChase_ClearMotionFlagComponent(actor, 0x200);
    }
    if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque))
        return;
    if ((u8)SceneActorReaction_BeginContactResponse(actor))
        return;
    if (!((s32)actor->base.stateTimer <= 20)) {
        SceneActorChase_ClearFlagComponent(
            (struct SceneActorChaseFlags16 *)&group->common.gate.flags, 6);
        SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAfterDelay, 14);
        SceneActorDelay_Prepare(&group->response, group->common.gate.control, 12,
                                group->common.gate.field41A);
        SceneActorChase_SetState(actor, 3, 1, 0);
        SceneActorChase_ArriveWithDirectFallback(actor);
        return;
    }
    actor->base.stateTimer++;
}

// confidence=low: approaches the navigation probe and selects the next dog behavior.

/* SceneActorControl_UpdateProbeApproach: control phase that moves the actor toward its nav probe descriptor (+0x5D0): turns on a probe event, otherwise accelerates; changes state on arrival */

u8 SceneActorReaction_IsRangeReady(struct ChaseActor *);

s32 Callback_InvokeActor(void *, void *);

void Dog_UpdateRetreatRun(struct ChaseActor *a);

u32 NavMesh_ConsumeProbeEvent(void *);

u8 SceneActorBehavior_RequestDescriptorTurn(void *, void *, u32, u32, s32);

u8 SceneActorBehavior_AccelerateTowardDescriptor(void *, void *, u32, u32, s32);

// confidence=low: approaches the navigation probe and selects the next dog state.

void Dog_RunRetreat(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *nav = &actor->group;
    struct Dog *dog = actor->base.context;
    s32 speed;
    u32 bit;
    u32 *flags;

    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        SceneActorChase_SetControl(actor, Dog_UpdateRetreatRun, DOG_CONTROL_RETREAT_RUN);
        bit = DOG_FLAG_RETREATING;
        flags = &dog->flags;
        *flags |= bit;
    }
    speed = Callback_InvokeActor(actor, actor->base.animationQuery.opaque);
    actor->base.animationDurationScale = 0x20;
    SceneActorTurn_ApplyActorDuration(actor);
    if (NavMesh_ConsumeProbeEvent(nav->route)) {
        if (SceneActorBehavior_RequestDescriptorTurn(actor, nav->route, 0x20, 0x20, speed)) {
            Chase_SetBehavior(actor, DOG_ACTION_TURN_THEN_RETREAT);
        }
    } else if (SceneActorBehavior_AccelerateTowardDescriptor(actor, nav->route, 0x20, 0x20,
                                                             speed)) {
        SceneActorChase_SetState(actor, 3, 1, 0);
        bit = DOG_FLAG_RETREAT_DONE;
        flags = &dog->flags;
        *flags |= bit;
        return;
    }
    if (Dog_IsAttackReady(actor)) {
        if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque)) {
            return;
        }
        if (SceneActorReaction_BeginContactResponse(actor)) {
            return;
        }
    }
    actor->base.stateTimer++;
}

/* Dog_TurnThenRetreat: queues control 2 once, runs the callback while the action timer has expired, else switches phase */

void Dog_TurnThenRetreat(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        SceneActorChase_SetControl(actor, actor->base.onEntry, 2);
    }
    if (Dog_IsAttackReady(actor)) {
        if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque))
            return;
        if (SceneActorReaction_BeginContactResponse(actor))
            return;
    }
    if (actor->base.stepDone)
        Chase_SetBehavior(actor, DOG_ACTION_RETREAT);
    else
        ++actor->base.stateTimer;
}

/* Dog_TurnTowardTarget: same code as SceneActorControl_UpdateEntryRecoveryPhase at another address (ported by relatives.py; provisional name) */

void Dog_TurnTowardTarget(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        SceneActorChase_SetControl(actor, actor->base.onEntry, 2);
    }
    if (Dog_IsAttackReady(actor)) {
        if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque))
            return;
        if (SceneActorReaction_BeginContactResponse(actor))
            return;
    }
    if (actor->base.stepDone) {
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 1, 0);
        SceneActorChase_SetControl(actor, Dog_WaitUntilAttackReady, DOG_CONTROL_WAIT_TO_ATTACK);
    } else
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
void SceneActorReaction_UpdateContactRoute(struct ChaseActor *);
void SceneActorControl_UpdateEntryTransition(struct ChaseActor *);
static void *sDogActionHandlers[] = {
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
    SceneActorReaction_UpdateContactRoute,
    SceneActorControl_UpdateEntryTransition,
    Dog_BeginDelayedRouteRecovery,
    Dog_RushPlayer,
    Dog_RouteToMarkedPosition,
    Dog_RunRetreat,
    Dog_TurnThenRetreat,
    Dog_TurnTowardTarget,
};

void Dog_InstallActionTable(struct ChaseActor *actor)
{
    actor->base.actionCallbacks = sDogActionHandlers;
}

s32 Dog_PrepareFrame(void *p);

void SceneActorControl_DispatchControl(void *);

s32 Dog_FinishFrame(void *p);

s32 Dog_Update(void *object)
{
    struct ChaseActor *actor = object;
    Dog_PrepareFrame(actor);
    if (actor->base.hitLockTimer == 0) {
        Callback_InvokeActor(actor, actor->base.stateCallbacks[actor->base.state]);
        SceneActorControl_DispatchControl(actor);
    }
    Dog_FinishFrame(actor);
    return 1;
}

void SceneActor_UpdateBehaviorCallbacks(void *);

s32 Dog_OnAuxiliaryUpdate(void *actor)
{
    SceneActor_UpdateBehaviorCallbacks(actor);
    return 0;
}

void SceneActorEffects_ReleaseResources(void *);

s32 Dog_ReleaseResources(void *p)
{
    SceneActorEffects_ReleaseResources(p);
    return 0;
}

void *Heap_Alloc(s32 size); /* first-fit allocation from gHeapHead; NULL on failure */

void Memory_Clear(void *dst, s32 bytes); /* zero fill (bytes, then CpuSet words) */

void SceneActorRegistry_SetObjectContext(void *, void *, s32, s32);

void Dog_RefreshProfile(struct ChaseActor *actor);

void Dog_InitColliders(struct ChaseActor *actor);

void SceneActorBehavior_InitializeShadow(void *);

void SceneActorTerrain_ReadScriptParameters(void *);

void SceneActorPlacement_HideActor(void *, s32);

s32 Anim_Step(void *, void *);

void SceneActorBehavior_InstallCallbackTables(void *);

u8 SceneActorRegistry_LinkActor(void *);

void SceneActorScript_OnCommand(void *actor, const u16 *command);

void SceneActorPlacement_ResetStateThree(void);

void SceneActorReaction_BeginTargetRecovery(void);

u32 SceneActorReaction_OnEnemyDefault(void);

void SceneActorReaction_ResolvePlacementDamage(void);

s32 Dog_Update(void *object);

u16 Dog_GetStepSpeed(struct ChaseActor *actor);

void Dog_UpdateCardinalTurn(struct ChaseActor *actor);

void Dog_UpdateContactRecovery(struct ChaseActor *actor);

void Dog_PlayWalkAnimation(struct ChaseActor *actor);

void Dog_PlayStandAnimation(struct ChaseActor *actor);

void Dog_UpdateDefeat(struct ChaseActor *actor);

void Dog_OnHidden(void);

u8 SceneActorTarget_UpdateTrackedContact(void *);

s32 Dog_ResolvePendingObject(struct ChaseActor *actor);

void Dog_UpdateDowned(struct ChaseActor *, s32);

void Dog_ResumeAfterReaction(struct ChaseActor *a);

void Dog_OnSecondaryReactionCleanup(void);

void Dog_ResetActionState(struct ChaseActor *actor);

void Dog_UpdateTargetGate(struct ChaseActor *p);

s32 Dog_ChooseReactionBehavior(struct ChaseActor *a);

void Dog_OnClearActivityFlag(struct ChaseActor *actor);

void Dog_RestoreRoute(struct ChaseActor *actor);

void Dog_UpdateTurnSequence(struct ChaseActor *actor, s32 frame);

void Dog_InstallActionTable(struct ChaseActor *actor);

void Dog_InstallAlertTable(struct ChaseActor *actor);

void Dog_InstallAttackTable(struct ChaseActor *actor);

s32 Dog_OnAuxiliaryUpdate(void *);

s32 Dog_ReleaseResources(void *p);

static inline struct Dog *DogInit_Context(struct ChaseActor *actor)
{
    return actor->base.context;
}

static inline void DogInit_Reset(void *object)
{
    struct Dog *context = object;
    context->flags = 0;
    context->turnClockwise = 0;
}

static inline void DogInit_EnableInitialFlags(struct ChaseActor *actor)
{
    MonsterInit_SetTargetingFlags(&actor->base.tracking, 1);
    MonsterInit_SetBehaviorFlags(actor, 0x1600000);
    MonsterInit_SetStatusFlags(actor, 8);
}

static inline void DogInit_InstallCompletionCallbacks(struct ChaseActor *actor)
{
    actor->base.onMessage = SceneActorScript_OnCommand;
    actor->base.update = (SceneActorResultCallback)Dog_OnAuxiliaryUpdate;
    actor->base.destroy = Dog_ReleaseResources;
}

s32 Dog_Init(void *object)
{
    struct Dog *dog = object;
    struct ChaseActor *actor = &dog->chase;
    struct SceneActorChaseGroup *group = &dog->chase.group;
    // concession-ok(const-local): Both CpuSet fills read the same fixed source word.
    u32 zero;
    struct ContactPosition widgetOffset;
    u32 hidden;

    DogInit_Reset(dog);
    SceneActorRegistry_SetObjectContext(actor, actor, 0, 1);
    MonsterInit_SetCategory(actor, MONSTER_CATEGORY_DOG);
    Dog_RefreshProfile(actor);
    if (MonsterInit_GetDrawableKind(actor) == 0) {
        u8 *heap;
        actor->base.drawable = Heap_Alloc(sizeof(struct SceneActorAnimationSequenceDrawable));
        Memory_Clear(actor->base.drawable, sizeof(struct SceneActorAnimationSequenceDrawable));
        heap = MonsterInit_Drawable(actor);
        MonsterInit_InitializeSprite(heap, 0xD635, 0xF6E7);
        if (MonsterInit_GetCategory(actor) == 0x11 || MonsterInit_GetCategory(actor) == 0x17)
            heap[7] = 1;
        actor->base.body.direction = 0;
    } else {
        u8 *heap;
        actor->base.drawable = Heap_Alloc(sizeof(struct SceneActorAnimationTileDrawable));
        Memory_Clear(actor->base.drawable, sizeof(struct SceneActorAnimationTileDrawable));
        heap = MonsterInit_Drawable(actor);
        MonsterInit_ClearPosition(&zero, &widgetOffset);
        MonsterInit_InitializeWidget(heap, 0xCB05, 0xD635, &widgetOffset);
        actor->base.animationIndex = 0xFF;
    }
    MonsterInit_InitializePursuitBody(&dog->chase, &zero);

    if (Script_SeekToKeyword('P')) {
        dog->leapCooldownFrames = (Script_GetPc() ? Script_GetValue() : 200);
        dog->breathCooldownFrames = (Script_GetPc() ? Script_GetValue() : 320);
    }
    if (Script_SeekToKeyword('Y')) {
        MonsterInit_ReadScriptWord(&dog->rushLeapRangeSquared, 0);
        dog->rushLeapRangeSquared *= dog->rushLeapRangeSquared;
        dog->rushInterval = (Script_GetPc() ? Script_GetValue() : 640);
        dog->rushIntervalChasing = (Script_GetPc() ? Script_GetValue() : 640);
    }
    dog->itemDamagePercent = Script_GetKeywordValue('d', 50);
    if (!dog->itemDamagePercent)
        dog->itemDamagePercent = 50;
    dog->stolenSlot = -1;
    dog->stolenParameter = 0;

    MonsterInit_ReadPalette(actor, 0x273, 0x192);
    Dog_InitColliders(actor);
    MonsterInit_InstallSequenceCallbacks(
        actor, Dog_Update, Dog_GetStepSpeed, Dog_UpdateCardinalTurn, Dog_PlayWalkAnimation,
        Dog_PlayStandAnimation, Dog_OnHidden, Dog_UpdateContactRecovery,
        Dog_UpdateDefeat, SceneActorReaction_OnEnemyDefault,
        SceneActorTarget_UpdateTrackedContact, Dog_ResolvePendingObject,
        SceneActorReaction_ResolvePlacementDamage, SceneActorPlacement_ResetStateThree);
    MonsterInit_InitializeGroupWithBounds(group, &dog->routeProbe, &dog->destination,
                                          Dog_UpdateDowned, Dog_ResumeAfterReaction,
                                          SceneActorReaction_BeginTargetRecovery,
                                          Dog_OnSecondaryReactionCleanup, 1, &actor->base.body);
    SceneActorMovement_ResolveRoutePosition(dog);
    MonsterInit_SetRouteReset(actor, Dog_ResetActionState);
    MonsterInit_SetReactionGate(actor, Dog_UpdateTargetGate);
    MonsterInit_SetContactCallback(actor, Dog_ChooseReactionBehavior);
    group->responseCallback = Dog_OnClearActivityFlag;
    group->routeRestoreCallback = Dog_RestoreRoute;
    group->turnControl = Dog_UpdateTurnSequence;
    group->common.gate.field41A = 20;
    actor->base.bounceTenths = 0;
    DogInit_EnableInitialFlags(actor);
    SceneActorBehavior_InitializeShadow(actor);
    SceneActorTerrain_ReadScriptParameters(actor);
    MonsterInit_ReadInitialMode(&dog->chase);
    hidden = 0;
    if (MonsterInit_TestMotionFlags(actor, 4)) {
        MonsterInit_SetStatusFlags(actor, 0x2000);
        hidden = 1;
    }
    if (hidden != 1) {
        MonsterInit_SetState(actor, 0, 0, 0);
        SceneActorChase_SetControl(actor, MonsterInit_GetStandingControl(actor), 0);
    }
    MonsterInit_InitializeRegion(actor);
    if (MonsterInit_TestMotionFlags(actor, 0x40))
        MonsterInit_MaskColliderFlags(&actor->base.colliderA, ~0x100);
    if (Script_GetKeywordValue('S', 0) || !MonsterInit_IsInCurrentRegion(actor))
        SceneActorPlacement_HideActor(actor, 0);
    SceneActorAnimation_SelectDirectionalEntry((void *)actor, DOG_ANIM_STAND);
    if (actor->base.drawableKind == 0)
        DisplaySequence_Step(actor->base.drawable);
    else {
        struct SceneActorAnimationTileDrawable *drawable = actor->base.drawable;
        Anim_Step(&drawable->tile, drawable);
    }
    MonsterInit_ClearReceiver(actor);

    {
        struct Dog *context = DogInit_Context(actor);
        u32 *leapRange;
        /* 512 units for the leap and the chase, 480 for the breath, 255 for the retreat. */
        if (MonsterInit_GetPaletteOffset(actor) == DOG_VARIANT_HOUND ||
            MonsterInit_GetPaletteOffset(actor) == DOG_VARIANT_HOUND_PLUS) {
            leapRange = &context->leapAttackRangeSquared;
            *leapRange = 0x40000;
            context->retreatRangeSquared = 0xFFFF;
            context->chaseRangeSquared = *leapRange;
        } else {
            context->leapAttackRangeSquared = 0x40000;
            leapRange = &context->leapAttackRangeSquared;
            context->breathRangeSquared = 0x38400;
            context->retreatRangeSquared = 0xFFFF;
            context->chaseRangeSquared = *leapRange;
        }
    }
    SceneActorBehavior_InstallCallbackTables(actor);
    Dog_InstallActionTable(actor);
    Dog_InstallAlertTable(actor);
    Dog_InstallAttackTable(actor);
    MonsterInit_SaveControl(MonsterInit_SavedControlOf(actor), actor);
    DogInit_InstallCompletionCallbacks(actor);
    if (!SceneActorRegistry_LinkActor(actor))
        return -1;
    return 0;
}

s32 Dog_Init(void *object);

void Heap_Free(void *);

void Dog_Create(void)
{
    struct Dog *dog = Heap_Alloc(sizeof(*dog));
    if (dog != NULL) {
        Memory_Clear(dog, sizeof(*dog));
        if (Dog_Init(dog) < 0) {
            Dog_ReleaseResources(dog);
            Heap_Free(dog);
        }
    }
}

#include "monsters/mimic_states.h"

/* From here to the end of the unit: five of the Mimic's route behaviors (sMimicActionHandlers
 * in mimic.c), which the ROM places after the Dog. They take the Mimic, not the Dog:
 * DogApproachContext and the `struct Dog *` parameter below read struct Mimic's originCell
 * (0x658) and reactionFlags (0x65C). struct Mimic cannot be named here because mimic.h's
 * prototypes conflict with this unit's. */

static inline void clearRouteFlag(u32 *flags)
{
    u32 mask = ~0x1000000;
    *flags &= mask;
}

/* Action 0: on entry, clear the chase (gate, flags, any interaction, target) and stand closed
 * (onStanding, control 0); every frame look for the player (contactQuery, Mimic_LookForPlayer).
 * Measured: closed until the hit that took it below half health. */
void Mimic_WaitClosed(struct ChaseActor *actor)
{
    u32 mask;
    if (Chase_TakeArrived(actor)) {
        struct SceneActorChaseTracking *tracking;
        struct SceneActorRegistryControl *control;
        u16 *flags;
        actor->base.animationDurationScale = 0x40;
        actor->group.common.gate.flags = 0;
        actor->group.common.gate.counter = 0;
        flags = &actor->base.motionFlags;
        mask = ~0x380;
        mask &= *flags;
        *flags = mask;
        tracking = &actor->base.tracking;
        {
            s32 mask = ~0x18;
            mask &= tracking->flags;
            tracking->flags = mask;
        }
        control = &actor->group.common.control;
        if (SceneActorTurn_ActorFlags(actor, 0x200000)) {
            clearRouteFlag(&actor->base.statusFlags);
            {
                u32 mask = ~0x200;
                mask &= *flags;
                *flags = mask;
            }
            control->mode = 0;
            control->targetId = 0;
            control->timer = 0;
        }
        {
            u32 mask = ~0x400;
            mask &= *flags;
            *flags = mask;
        }
        actor->group.turn.turnsRemaining = 0xFF;

        tracking->target = NULL;
        SceneActorChase_SetControl(actor, actor->base.onStanding, MIMIC_CONTROL_CLOSED);
    }
    Callback_InvokeActor(actor, actor->base.contactQuery.opaque);
}

/* Action 2: open (onAlternateEntry, control 1), then leap (action 15). Measured: 18 frames. */
void Mimic_Open(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeStateEntry(actor)) {
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, MIMIC_CONTROL_OPEN);
    }
    if (actor->base.stepDone)
        Chase_SetBehavior(actor, MIMIC_ACTION_LEAP);
    else
        Callback_InvokeActor(actor, actor->base.contactQuery.opaque);
}

void Mimic_PlayGiveUp(void);

/* Action 17: drop the target, mark the way home, close and show the gave-up bubble (control
 * 0x25, Mimic_PlayGiveUp), then open (action 2) and leap home. */
void Mimic_GiveUpChase(struct Dog *actor)
{
    u16 mask;
    struct ChaseFlags40 *flags;
    if (Chase_TakeArrived(&actor->chase)) {
        struct Dog *context;
        actor->chase.base.tracking.target = NULL;
        context = actor->chase.base.context;
        mask = MIMIC_FLAG_RETURN_HOME;
        flags = (void *)&context->collider.reactionFlags;
        flags->bits |= mask;
        SceneActorChase_SetControl(&actor->chase, Mimic_PlayGiveUp, MIMIC_CONTROL_GIVE_UP);
    }
    if (actor->chase.base.stepDone) {
        Chase_SetBehavior(&actor->chase, MIMIC_ACTION_OPEN);
    } else {
        Callback_InvokeActor(actor, actor->chase.base.contactQuery.opaque);
    }
}

void Mimic_PlayLeap(void);

/* Action 15: one leap (control 0x23, Mimic_PlayLeap), then land (action 16). Measured: 24
 * frames. */
void Mimic_Leap(struct ChaseActor *actor)
{
    if (Chase_TakeArrived(actor))
        SceneActorChase_SetControl(actor, Mimic_PlayLeap, MIMIC_CONTROL_LEAP);
    if (actor->base.stepDone)
        Chase_SetBehavior(actor, MIMIC_ACTION_LAND);
    else {
        Callback_InvokeActor(actor, actor->base.contactQuery.opaque);
        SceneActorChase_SetActorFlags(actor, 0x2000);
    }
}

void Mimic_PlayLanding(void);

u8 Mimic_IsTargetGone(void *);

/* struct Mimic's originCell and flags (mimic.h cannot be included here). */
struct MimicHomeView {
    u8 unknown0[0x658];
    u16 originCell;
    u8 unknown65A[2];
    u16 flags;
};

static inline u8 Mimic_TestFlag(struct MimicHomeView *context, u32 mask, u16 **flags)
{
    u16 *field = &context->flags;
    u32 value = *field & mask;
    *flags = field;
    if (value)
        return 1;
    return 0;
}

/* Action 16: land (control 0x24, Mimic_PlayLanding), stopping at the route goal. Then: back on
 * the home cell while returning, close (state 0, action 0); returning but elsewhere, leap again;
 * target gone, state 3 with the gate cleared; otherwise leap again (action 15). Measured: 18
 * frames, then another leap, for as long as the player was in reach. */
void Mimic_Land(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    struct MimicHomeView *context = actor->base.context;
    if (Chase_TakeArrived(actor))
        SceneActorChase_SetControl(actor, Mimic_PlayLanding, MIMIC_CONTROL_LAND);
    if (SceneActorBehavior_RequestDescriptorTurn(actor, group->route, 32, 32, 0)) {
        actor->base.secondaryMotion.x = 0;
        actor->base.secondaryMotion.z = 0;
    }
    if (actor->base.stepDone) {
        u16 *flags;
        if (Mimic_TestFlag(context, MIMIC_FLAG_RETURN_HOME, &flags)) {
            if (context->originCell == actor->base.terrainCell) {
                u32 bit = 1;

                ((struct ChaseFlags40 *)flags)->bits &= ~bit;
                actor->base.state = 0;
                actor->base.phase = 0;
                actor->base.behavior = 0;
                actor->base.stateTimer = 0;
                actor->base.stateEntered = 1;
            } else
                Chase_SetBehavior(actor, MIMIC_ACTION_LEAP);
        } else if (Mimic_IsTargetGone(actor)) {
            Chase_SetState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
            SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
            group->common.gate.counter = 0;
        } else
            Chase_SetBehavior(actor, MIMIC_ACTION_LEAP);
    } else
        Callback_InvokeActor(actor, actor->base.contactQuery.opaque);
}
