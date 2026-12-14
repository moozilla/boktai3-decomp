#include "scene/actor/scene_actor_status.h"
#include "scene/motion/scene_actor_gate.h"
#include "engine/math/random.h"
#include "scene/motion/scene_actor_displacement.h"
#include "scene/actor/scene_actor_init_actor.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "global.h"
#include "scene/collision/scene_actor_delayed_response.h"
#include "scene/motion/scene_actor_chase_reaction.h"
#include "scene/collision/scene_actor_contact_response.h"
#include "scene/actor/scene_actor_visibility.h"
#include "scene/actor/scene_actor_behavior.h"
#include "scene/actor/scene_actor_reaction.h"
#include "scene/motion/scene_actor_turn.h"
#include "scene/motion/scene_actor_route.h"
#include "engine/video/display_sequence.h"
#include "scene/actor/scene_actor_reset.h"
#include "engine/engine.h"
#include "scene/motion/scene_actor_chase.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "debug.h"
#include "scene/actor/scene_actor_registry.h"
#include "script/script_utility.h"
#include "engine/ram.h"
#include "scene/actor/scene_actor_control_motion.h"
#include "npc/manager/scene_actor_animation.h"
#include "engine/video/display_sequence_inline.h"
#include "player/player.h"
#include "scene/motion/scene_actor_availability.h"
#include "monsters/spider.h"
#include "effects/shadows/scaled_shadow_types.h"
#include "engine/engine_globals.h"
#include "scene/actor/scene_actor_init_dispatch.h"
#include "engine/video/render.h"
#include "monsters/scene_actor_init_group.h"
#include "monsters/scene_actor_init_graphics.h"
#include "monsters/scene_actor_init_body.h"
#include "bosses/vanargand/vanargand_projectiles.h"
#include "monsters/centipede/packed_centipede_halfwords_layout.h"

void Spider_OnAttackCollision(u8 *unused, struct ContactCollider *contact, struct ChaseActor *actor)
{
    int mask;
    u32 *flags;
    if (!SceneActor_ActionsBlocked(actor) && (contact->contactFlags & 0xF)) {
        actor->base.spottedObjectId = contact->collisionId;
        flags = &actor->base.statusFlags;
        mask = 0xFEFFFFFF;
        *flags &= mask;
    }
}

void SceneActorBehavior_ApplyContactReaction(struct ContactCollider *, struct ContactCollider *,
                                             struct RoomActor *);

static inline u8 Spider_IsOutOfPlay(struct RoomActor *actor)
{
    if (actor) {
        u32 mask = 0x40;
        if (actor->motionFlags & mask)
            return 1;
        mask = ROOM_ACTOR_STATUS_INACTIVE;
        if (actor->statusFlags & mask)
            return 1;
        if (actor->health <= 0)
            return 1;
    }
    return 0;
}

/* The body collider's callback. A source collider with flag 0x1000 always reaches the shared
 * reaction; any other only when the point under it (its x and z moved back by half its height
 * above the spider) lies inside the spider's body bounds, so an attack from above that only
 * clips the top of the box misses. The source's own callback runs first. */
void Spider_OnBodyContact(struct ContactCollider *source, struct ContactCollider *body,
                          struct RoomActor *actor)
{
    struct ContactPosition point;
    s32 lean;
    s16 center, radius;
    if (Spider_IsOutOfPlay(actor))
        return;
    if (ContactCollider_TestFlags(source, 0x1000)) {
        SceneActorBehavior_ApplyContactReaction(source, body, actor);
        return;
    }
    lean = (source->position.y - body->position.y) >> 1;
    point.x = source->position.x - lean;
    point.z = source->position.z - lean;
    center = body->position.x;
    radius = body->bounds.x;
    if (center + radius <= point.x)
        return;
    if (center - radius >= point.x)
        return;
    center = body->position.z;
    radius = body->bounds.z;
    if (center + radius <= point.z)
        return;
    if (center - radius >= point.z)
        return;
    if (source->callback)
        source->callback(source, body, source->owner);
    SceneActorBehavior_ApplyContactReaction(source, body, actor);
}

void SceneActorAnimation_SelectDirectionalEntry(struct RoomActor *, s32);

void Spider_OnWalk(struct RoomActor *actor)
{
    SceneActorControl_TakeFlag(&actor->controlEntered);
    SceneActorAnimation_SelectDirectionalEntry(actor, SPIDER_ANIM_WALK);
}

void Spider_OnStand(struct RoomActor *actor)
{
    SceneActorControl_TakeFlag(&actor->controlEntered);
    SceneActorAnimation_SelectDirectionalEntry(actor, SPIDER_ANIM_IDLE);
}

static inline u8 Spider_TargetDirection(struct ChaseActor *actor)
{
    return ((actor->base.nextDirection + 5) & 7) << 5;
}

static inline void Spider_StepDirection(struct SceneActorBody *body, s32 target, s32 step)
{
    s32 current = body->direction;
    s32 difference = current - target;
    s32 magnitude = difference;
    if (magnitude < 0)
        magnitude = -magnitude;
    if (magnitude <= step)
        body->direction = target;
    else if (current < target) {
        s32 distance = difference;
        if (distance < 0)
            distance = -distance;
        if (distance <= 128)
            body->direction = current + step;
        else
            body->direction = current - step;
    } else if (current > target) {
        if (difference < 0)
            difference = -difference;
        if (difference <= 128)
            body->direction = current - step;
        else
            body->direction = current + step;
    }
}

static inline void Spider_ApplyDuration(struct ChaseActor *actor)
{
    u16 *scale = SceneActorChase_PrepareAnimationScale(actor, 0xA02F);
    if (!actor->base.drawableKind)
        Anim_SetDurationScale(
            &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence,
            *scale);
    else
        Anim_SetFrameDurationScale(
            &((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile, *scale);
}

static inline u16 Spider_ReadCardinal(u8 direction)
{
    return ((direction + 0x60) >> 6) & 3;
}

void Spider_OnTurn(struct ChaseActor *actor)
{
    struct SceneActorBody *body = &actor->base.body;
    struct DisplaySequenceState *sequence;
    s32 direction, facing, difference;
    if (SceneActorReaction_TakePrepared(actor)) {
        body->direction = (SceneActorTurn_Cardinal(body->direction) << 6) - 64;
        direction = ((body->direction + 0x60) >> 6) & 3;
        facing = actor->base.nextDirection;
        facing >>= 1;
        if (direction != facing) {
            difference = facing - direction;
            if (difference < 0)
                difference = -difference;
            if (difference == 2)
                goto turn;
        }
        actor->base.stepDone = 1;
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, SPIDER_ANIM_IDLE);
        return;
    turn:
        switch (direction) {
            case 0:
                SceneActorTurn_SelectAnimation(actor, 5, 0, 0);
                break;
            case 1:
                SceneActorTurn_SelectAnimation(actor, 5, 1, 0);
                break;
            case 2:
                SceneActorTurn_SelectAnimation(actor, 5, 0, 4);
                break;
            case 3:
                SceneActorTurn_SelectAnimation(actor, 5, 1, 4);
                break;
        }
    }
    sequence = &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence;
    if (sequence->elapsed == 0) {
        s32 target = Spider_TargetDirection(actor);
        Spider_StepDirection(body, target, 64);
    }
    Spider_ApplyDuration(actor);
    if (actor->base.restart) {
        actor->base.stepDone = 1;
        actor->base.body.direction = (Spider_ReadCardinal(actor->base.body.direction) << 6) - 64;
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, SPIDER_ANIM_IDLE);
    }
}

void ScaledShadow_Enable(struct ScaledShadow *);

void ScaledShadow_Destroy(struct ScaledShadow *);

void SceneActorReaction_RestoreAlternateAfterDelay(void);

/* Clears bits of a 16-bit flag word through the shared s16 bitfield view. The plain
 * `flags &= mask` on Spider.flags does not match (Spider_Pause); the view stays visible. */
static inline void Spider_ClearFlagBits(struct SceneActorReactionMotionFlags *flags, u32 mask)
{
    flags->bits &= mask;
}

static inline void Spider_EnableCollider(struct ContactCollider *collider)
{
    u32 mask = ~CONTACT_COLLIDER_DISABLED;
    collider->flags &= mask;
}

static inline void Spider_ClearFlags(struct Spider *spider, u32 mask)
{
    spider->flags &= mask;
}

/* The drop control of a spider placed with keyword 'f' (Spider_Init): it hangs heightOffset
 * above the floor, hidden and out of contact, with only its scaled shadow on the floor, until
 * the airborne motion lands it (status bit 0x10, set by SceneActorMovement_UpdateAirborne).
 * Then it shows, takes contact again and stands for 20 frames before it walks. */
void Spider_UpdateDrop(struct ChaseActor *actor)
{
    struct Spider *spider = actor->base.context;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        SceneActorAnimation_SelectDirectionalEntry(actor, SPIDER_ANIM_IDLE);
        ScaledShadow_Enable(&((struct SpiderShadows *)actor->base.shadow)->scaled);
        {
            u32 mask = ROOM_ACTOR_PLACEMENT_HIDDEN;
            actor->base.placementFlags = mask | actor->base.placementFlags;
        }
        EffectCollision_Disable(&actor->base.colliderB);
        EffectCollision_Disable(&actor->base.colliderA);
    }
    {
        u32 landed = 0x10;
        if (actor->base.statusFlags & landed) {
            struct SpiderShadows *shadows = (void *)actor->base.shadow;
            if (shadows->scaled.active)
                ScaledShadow_Destroy(&shadows->scaled);
            Spider_ClearFlagBits((void *)&actor->base.placementFlags,
                                       ~ROOM_ACTOR_PLACEMENT_HIDDEN);
            Spider_EnableCollider(&actor->base.colliderB);
            Spider_EnableCollider(&actor->base.colliderA);
            SceneActorDelay_Prepare(&actor->group.response, actor->base.onStanding,
                                    SPIDER_BEHAVIOR_IDLE, 20);
            SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAlternateAfterDelay,
                                       SPIDER_CONTROL_DELAYED_RESTORE);
            Chase_SetState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 1, 0);
            Spider_ClearFlags(spider, ~SPIDER_HIDDEN);
        }
    }
}

s32 SceneActorControl_CreateFromPosition(void *);

/* The pause control (behavior SPIDER_BEHAVIOR_PAUSE): the spider holds animation
 * SPIDER_ANIM_PAUSE for pauseFrames, then gives up a coffin route and, 60 frames later, either
 * walks on (navigate) or stands (idle). A variant-0 spider that can leave a sprite at its feet
 * (SceneActorControl_CreateFromPosition; what the sprite shows is not measured) always walks
 * on; otherwise it walks on one time in four. */
void Spider_Pause(struct ChaseActor *actor, s32 frame)
{
    struct Spider *spider = actor->base.context;
    struct SceneActorBody *body = &actor->base.body;
    struct SceneActorChaseGroup *group;
    SceneActorControl_TakeFlag(&actor->base.controlEntered);
    SceneActorAnimation_SelectDirectionalEntry(&actor->base, SPIDER_ANIM_PAUSE);
    if (frame <= spider->pauseFrames)
        return;
    group = &actor->group;
    Spider_ClearFlagBits((struct SceneActorReactionMotionFlags *)&spider->flags,
                         ~SPIDER_TETHER_PENDING);
    if (actor->base.paletteOffset == 0 && SceneActorControl_CreateFromPosition(body) >= 0) {
        SceneActorDelay_Prepare(&group->response, actor->base.onAlternateEntry,
                                SPIDER_BEHAVIOR_NAVIGATE, 60);
        SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAlternateAfterDelay,
                                   SPIDER_CONTROL_DELAYED_RESTORE);
        Chase_SetState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 1, 0);
    } else {
        if (((Random_NextSample() >> 3) & 3) == 0) {
            SceneActorDelay_Prepare(&group->response, actor->base.onAlternateEntry,
                                    SPIDER_BEHAVIOR_NAVIGATE, 60);
            SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAlternateAfterDelay,
                                       SPIDER_CONTROL_DELAYED_RESTORE);
            Chase_SetState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 1, 0);
        } else {
            SceneActorDelay_Prepare(&group->response, actor->base.onStanding,
                                    SPIDER_BEHAVIOR_IDLE, 60);
            SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAlternateAfterDelay,
                                       SPIDER_CONTROL_DELAYED_RESTORE);
            Chase_SetState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 1, 0);
        }
    }
}

void Spider_OnSecondaryColliderContact(void)
{
}

void Spider_OnActionEvent(void)
{
}

void Sound_PlaySong(u32);

void SceneColliderEffect_SpawnAimedSprite(void *, void *, u32, u32, u32);

void Spider_SelectRouteEntryAwayFromTarget(struct ChaseActor *actor);

void SceneActorMovement_ResolveRoutePosition(void *);

/* Retreat: run (behavior SPIDER_BEHAVIOR_RETREAT) to the first home-route waypoint that lies
 * away from the target, with the gate control installed and armed (SceneActorChase_ArmGate);
 * Spider_WaitForRetreatGate returns to navigation when the gate counter runs out. */
static inline void Spider_BeginRetreat(struct ChaseActor *actor,
                                       const struct SceneActorRegistryControlGroup *group)
{
    Chase_SetBehavior(actor, SPIDER_BEHAVIOR_RETREAT);
    SceneActorChase_SetControl(actor, group->gate.control, SPIDER_CONTROL_RETREAT_GATE);
    Spider_SelectRouteEntryAwayFromTarget(actor);
    SceneActorMovement_ResolveRoutePosition(actor);
    SceneActorChase_ArmGate(actor);
}

/* The shot control (Spider_WatchForPlayerAhead, a player seen far ahead): play the windup
 * animation; on its sequence frame 3 play sound 0x114 and fire an aimed collider effect at the
 * target with attack set 1; after 60 frames and the animation's end, retreat. */
void Spider_UpdateShotWindup(struct ChaseActor *actor, s32 frame)
{
    struct DisplaySequenceState *sequence =
        &((struct SceneActorControlMotionDrawable *)actor->base.drawable)->sequence;
    struct SceneActorRegistryControlGroup *group = &actor->group.common;
    struct Spider *spider = actor->base.context;
    struct SceneActorBody *body = &actor->base.body;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        SceneActorChase_SetMotionFlags(actor, 0x100);
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, SPIDER_ANIM_SHOOT);
        SceneActorChase_ClearActorFlags(actor, 0x4000);
        spider->shotTarget = actor->base.tracking.target;
    }
    if (sequence->index == 3 && sequence->elapsed == 0) {
        Sound_PlaySong(0x114);
        if (spider->shotTarget)
            SceneColliderEffect_SpawnAimedSprite(
                body, spider->shotTarget, actor->base.attacks.power[1],
                actor->base.attacks.knockback[1], actor->base.attacks.invincibilityFrames[1]);
    }
    if (actor->base.restart && frame > 60) {
        ActorStatus_ClearMotionFlags(actor, 0x100);
        Spider_BeginRetreat(actor, group);
    }
}

/* The gate control of a retreat (group.common.gate.control): walk until the gate counter that
 * Spider_BeginRetreat armed reaches 0, then navigate again. */
void Spider_WaitForRetreatGate(struct ChaseActor *actor)
{
    struct SceneActorRegistryControlGroup *group = &actor->group.common;
    if (SceneActorReaction_TakePrepared(actor)) {
        DEBUG_PRINT();
    }
    SceneActorAnimation_SelectDirectionalEntry((void *)actor, SPIDER_ANIM_WALK);
    if (group->gate.counter == 0) {
        SceneActorChase_ClearMotionFlagComponent(actor, SCENE_ACTOR_MOTION_GATE_CONTROL);
        Chase_SetState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, SPIDER_BEHAVIOR_NAVIGATE);
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, SPIDER_CONTROL_WALK);
    }
}

// confidence=low: eases landing displacement, then restores route pursuit.

void Spider_UpdateHitKnockback(struct ChaseActor *actor, s32 frame)
{
    struct DisplaySequenceState *seq =
        &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        struct Spider *context = actor->base.context;
        SceneActorChase_ClearBits(&context->flags, SPIDER_PURSUING_PLAYER | SPIDER_TETHER_PENDING);
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, SPIDER_ANIM_HURT);
        SceneActorChase_SetMotionFlags(actor, 0x20);
    }
    MonsterInit_SetStatusFlags(actor, 0x10000);
    MonsterInit_SetBehaviorFlags(actor, 0x2000);
    if (frame <= 17 && seq->index == 1)
        seq->elapsed = 0;
    if (SceneActorDisplacement_Step(&actor->base)) {
        struct SceneActorRegistryControlGroup *group = &actor->group.common;
        actor->base.stepDone = 1;
        Spider_BeginRetreat(actor, group);
        ActorStatus_ClearMotionFlags(actor, 0x20);
        actor->base.body.direction = actor->base.tracking.heading;
        SceneActorChase_SetBehaviorFlags(actor, 0x10);
    }
}

void *Bestiary_GetEntryForActor(u32, u32);

void Bestiary_UnlockEntry(void *);

void SceneActorBehavior_CallDropScript(struct RoomActor *);

void SceneActorPlacement_PlayCategoryEventSound(struct ChaseActor *);

u8 Sprite_BlinkUntilExpired(void *, s32, s32, s32);

void Spider_UpdateDefeat(struct ChaseActor *actor, s32 frame)
{
    s32 values[8];
    struct ScriptUtilityArguments arguments;
    u16 script;
    u32 *stateFlags;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, SPIDER_ANIM_HURT);
        SceneActorPlacement_PlayCategoryEventSound(actor);
        actor->base.defeatTimer = 60;
        actor->base.unknown2BA[0] = Random_NextSample();
        actor->base.unknown2BA[1] = 1;
    }
    if (SceneActorContact_ReadActorFlags(actor, 0x8000, &stateFlags))
        return;
    if (Sprite_BlinkUntilExpired(actor->base.drawable, frame, 10, 30)) {
        actor->base.stepDone = 1;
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
        if (!SceneActorChase_QueryMotionFlagComponent(actor, 0x4000) &&
            (u32)(actor->base.category - 11) > 2)
            Bestiary_UnlockEntry(
                Bestiary_GetEntryForActor(actor->base.category, actor->base.paletteOffset));
        {
            u32 mask = 0x400;
            if (!((*stateFlags) & mask)) {
                SceneActorBehavior_CallDropScript(&actor->base);
            }
        }
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, SPIDER_CONTROL_DEFEATED);
        MonsterInit_SetState(actor, SCENE_ACTOR_STATE_WITHDRAWN, 0, SCENE_ACTOR_WITHDRAWN_HIDE_OFFSCREEN);
    } else if (SceneActorVisibility_IsHidden(actor)) {
        ActorShadow_Disable(actor->base.shadow);
    } else {
        ActorShadow_Enable(actor->base.shadow);
    }
}

void Spider_UpdatePursuitFlag(struct ChaseActor *);

void Spider_UpdateCoffinTimer(struct ChaseActor *p);

void Spider_UpdateLightSlowdown(struct ChaseActor *a);

void SceneActorPlacement_EmitTimedParticles(void *);

u32 Spider_UpdatePreAction(struct ChaseActor *actor)
{
    Spider_UpdatePursuitFlag(actor);
    Spider_UpdateCoffinTimer(actor);
    Spider_UpdateLightSlowdown(actor);
    SceneActorPlacement_EmitTimedParticles(actor);
    return 1;
}

/* Behavior 16 waits for the contact windup control to finish. */

void Spider_WaitForShot(void)
{
}

// confidence=low: follows the route probe, then selects a new route point outside link mode.

u8 SceneActor_IsFacingNearbyTarget(struct ChaseActor *);

s32 Callback_InvokeActor(void *, void *);

u8 SceneActorReaction_BeginContactResponse(struct ChaseActor *);

void SceneActorPhase_SelectLinkedAnimation(void);

void Anim_SetDurationScale(void *, u32);

void Anim_SetFrameDurationScale(void *, u32);

u32 NavMesh_ConsumeProbeEvent(void *);

u8 SceneActorBehavior_RequestDescriptorTurn(void *, void *, u32, u32, s32);

u8 SceneActorBehavior_AccelerateTowardDescriptor(void *, void *, u32, u32, s32);

// confidence=low: advances Spider toward its route probe and resumes route control on arrival

void Spider_UpdateRetreat(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    s32 speed;
    u16 *scale;
    if (actor->base.stateEntered)
        actor->base.stateEntered = 0;
    speed = Callback_InvokeActor(actor, actor->base.animationQuery.opaque);
    scale = SceneActorChase_PrepareAnimationScale(actor, 0xA02F);
    if (!actor->base.drawableKind) {
        struct SceneActorAnimationSequenceDrawable *drawable = actor->base.drawable;
        Anim_SetDurationScale(&drawable->sequence, *scale);
    } else {
        struct SceneActorAnimationTileDrawable *drawable = actor->base.drawable;
        Anim_SetFrameDurationScale(&drawable->tile, *scale);
    }
    if (NavMesh_ConsumeProbeEvent(group->route)) {
        if (SceneActorBehavior_RequestDescriptorTurn(actor, group->route, 32, 32, speed)) {
            Chase_SetBehavior(actor, SPIDER_BEHAVIOR_RETREAT_TURN);
            return;
        }
    }
    if (SceneActorBehavior_AccelerateTowardDescriptor(actor, group->route, 32, 32, speed)) {
        Chase_SetBehavior(actor, SPIDER_BEHAVIOR_RETREAT);
        SceneActorChase_SetControl(actor, group->common.gate.control, SPIDER_CONTROL_WALK);
        Spider_SelectRouteEntryAwayFromTarget(actor);
        SceneActorMovement_ResolveRoutePosition(actor);
    } else {
        actor->base.stateTimer++;
        SceneActorChase_SetActorFlags(actor, 0x2000);
    }
}

// confidence=low: follows the route probe, then selects a new route point outside link mode.

// confidence=low: updates probe navigation and switches between turn, approach, and idle behaviors.

void Spider_UpdateWanderGoal(struct ChaseActor *input);

static inline u8 Spider_HasFlag(struct Spider *c, u32 mask)
{
    if (c->flags & mask)
        return 1;
    return 0;
}

static inline void ClearFlag(struct SceneActorReactionMotionFlags *p, u32 mask)
{
    p->bits &= mask;
}

static inline u32 GetFlags(struct ChaseActor *a, u32 mask, u32 **out)
{
    u32 *p = &a->base.behaviorFlags;
    u32 v = *p;
    v &= mask;
    *out = p;
    return v;
}

void Spider_UpdateProbeNavigation(struct ChaseActor *actor)
{
    struct Spider *context = actor->base.context;
    struct SceneActorChaseGroup *group = &actor->group;
    s32 speed;
    u32 *flags;
    u16 *scale;
    if (actor->base.stateEntered)
        actor->base.stateEntered = 0;
    if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque))
        return;
    speed = Callback_InvokeActor(actor, actor->base.animationQuery.opaque);
    scale = SceneActorChase_PrepareAnimationScale(actor, 0xA02F);
    if (!actor->base.drawableKind) {
        struct SceneActorAnimationSequenceDrawable *drawable = actor->base.drawable;
        Anim_SetDurationScale(&drawable->sequence, *scale);
    } else {
        struct SceneActorAnimationTileDrawable *drawable = actor->base.drawable;
        Anim_SetFrameDurationScale(&drawable->tile, *scale);
    }
    if (!GetFlags(actor, 0x4000, &flags) &&
        !Spider_HasFlag(actor->base.context, SPIDER_TETHER_PENDING))
        Spider_UpdateWanderGoal(actor);
    if (!(NavMesh_ConsumeProbeEvent(group->route))) {
        if (SceneActorBehavior_AccelerateTowardDescriptor(actor, group->route, 32, 32, speed)) {
            Chase_SetBehavior(actor, SPIDER_BEHAVIOR_IDLE);
            {
                u32 mask = ~0x4000;
                *flags &= mask;
            }
            ClearFlag(
                (struct SceneActorReactionMotionFlags *)&((struct Spider *)actor->base.context)
                    ->flags,
                ~SPIDER_PURSUING_PLAYER);
            return;
        }
    } else {
        if (SceneActorBehavior_RequestDescriptorTurn(actor, group->route, 32, 32, speed))
            Chase_SetBehavior(actor, SPIDER_BEHAVIOR_NAVIGATE_TURN);
    }
    if (!SceneActorChase_Bits32(flags, 0x4000) && context->wanderTimer > 0) {
        *flags |= 0x2000;
    }
    actor->base.stateTimer++;
}

/* Spider_WaitForNavigateTurn: tentative */

void Spider_WaitForNavigateTurn(struct ChaseActor *actor)
{
    if (Chase_TakeArrived(actor)) {
        SceneActorChase_SetControl(actor, actor->base.onEntry, SPIDER_CONTROL_TURN);
    } else {
        u8 result = Callback_InvokeActor(actor, actor->base.contactQuery.opaque);
        if (result == 0) {
            if (actor->base.stepDone) {
                SceneActorChase_SetState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, SPIDER_BEHAVIOR_NAVIGATE);
                SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, SPIDER_CONTROL_WALK);
            } else {
                actor->base.stateTimer++;
            }
        }
    }
}

static inline u8 Peek(struct ChaseActor *s)
{
    return s->base.stepDone;
}

void Spider_WaitForRetreatTurn(struct ChaseActor *actor)
{
    u8 entered = Chase_TakeArrived(actor);
    if (entered) {
        SceneActorChase_SetControl(actor, actor->base.onEntry, SPIDER_CONTROL_TURN);
    } else if (Peek(actor)) {
        struct SceneActorChaseGroup *group = &actor->group;
        void *fn;
        u32 kind;
        SceneActorChase_SetState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, SPIDER_BEHAVIOR_RETREAT);
        fn = group->common.gate.control;
        kind = 26;
        actor->base.controlEntered = 1;
        actor->base.stepDone = entered;
        actor->base.controlKind = kind;
        actor->base.target = fn;
        actor->base.controlFrame = entered;
        {
            u32 *flags = &actor->base.pendingControlFlags;
            s32 mask = -2;
            *flags &= mask;
        }
        actor->base.pendingControl = entered;
    } else {
        ++actor->base.stateTimer;
    }
}

/* Behavior 5. After 60 updates standing, pick a random home waypoint and either pause
 * (SPIDER_BEHAVIOR_PAUSE: variant 0 three times in four, others one in eight) or walk to it
 * (SPIDER_BEHAVIOR_NAVIGATE). While routing to the coffin, pause once within 0x40 of it.
 * Measured (docs/subsystems/monsters.md, Spider). */

void Spider_SelectRandomEntry(struct SceneActorRegistryRoute *route);

s32 Spider_TryRouteToCoffin(struct ChaseActor *a);

struct ContactPosition *TetherActor_GetPosition(void);

s32 Spider_IsNearCoffin(struct ChaseActor *actor, s32 xRange, s32 zRange);

static inline void Spider_BeginPause(struct ChaseActor *actor, struct Spider *context)
{
    Chase_SetState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, SPIDER_BEHAVIOR_PAUSE);
    SceneActorChase_SetControl(actor, Spider_Pause, SPIDER_CONTROL_PAUSE);
    context->pauseFrames = (Random_NextSample() & 0x7F) + 60;
}

static inline void Spider_WalkOn(struct ChaseActor *actor)
{
    Chase_SetState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, SPIDER_BEHAVIOR_NAVIGATE);
    SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, SPIDER_CONTROL_WALK);
}

void Spider_UpdateIdleWander(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    struct Spider *context = actor->base.context;

    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        SceneActorChase_SetControl(actor, actor->base.onStanding, SPIDER_CONTROL_STANDING);
        actor->base.animationDurationScale = 0x40;
    }
    if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque) == 0) {
        if (Spider_HasFlag(context, SPIDER_TETHER_PENDING)) {
            if ((u8)Spider_IsNearCoffin(actor, 0x40, 0x40)) {
                actor->base.animationDurationScale = 0x40;
                Spider_SelectRandomEntry(&group->homeRoute);
                SceneActorMovement_ResolveRoutePosition(actor);
                context->pauseFrames = 0;
                Chase_SetState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, SPIDER_BEHAVIOR_PAUSE);
                SceneActorChase_SetControl(actor, Spider_Pause, SPIDER_CONTROL_PAUSE);
            } else {
                Spider_TryRouteToCoffin(actor);
            }
        } else if ((s32)actor->base.stateTimer > 60) {
            Spider_SelectRandomEntry(&group->homeRoute);
            SceneActorMovement_ResolveRoutePosition(actor);
            if (actor->base.paletteOffset == 0) {
                if ((Random_NextSample() & 3) != 0) {
                    Spider_BeginPause(actor, context);
                } else {
                    Spider_WalkOn(actor);
                }
            } else {
                if ((Random_NextSample() & 7) == 0) {
                    Spider_BeginPause(actor, context);
                } else {
                    Spider_WalkOn(actor);
                }
            }
        } else {
            actor->base.stateTimer++;
        }
    }
}

void Spider_TickActionUntilComplete(struct RoomActor *actor)
{
    if (actor->stateEntered)
        actor->stateEntered = 0;
    if (!actor->contactQuery.predicate(actor))
        actor->stateTimer++;
}

/* Spider_TickActionTimer: Clears the queued flag and unconditionally increments the action timer */

void Spider_TickActionTimer(struct ChaseActor *actor)
{
    if (actor->base.stateEntered)
        actor->base.stateEntered = 0;
    actor->base.stateTimer++;
}

void SceneActorRoute_UpdateWaitPhase(struct ChaseActor *);
void SceneActorRoute_UpdateTriggeredWaitPhase(struct ChaseActor *);
void SceneActorRoute_UpdateAdvancePhase(struct ChaseActor *);
void SceneActorRoute_UpdateTimedPhase(struct ChaseActor *);
void SceneActorReaction_UpdateRouteRecovery(struct ChaseActor *);
void SceneActorRoute_UpdateDelayedEntry(struct ChaseActor *);
void SceneActorControl_UpdateContactWait(struct ChaseActor *);
static void *sSpiderActionHandlers[] = {
    SceneActorRoute_UpdateWaitPhase,
    SceneActorRoute_UpdateTriggeredWaitPhase,
    SceneActorRoute_UpdateAdvancePhase,
    SceneActorRoute_UpdateTimedPhase,
    NULL,
    Spider_UpdateIdleWander,
    Spider_WaitForNavigateTurn,
    Spider_UpdateProbeNavigation,
    NULL,
    SceneActorReaction_UpdateRouteRecovery,
    SceneActorRoute_UpdateDelayedEntry,
    SceneActorControl_UpdateContactWait,
    Spider_UpdateRetreat,
    Spider_WaitForRetreatTurn,
    NULL,
    Spider_TickActionUntilComplete,
    Spider_WaitForShot,
};

void SceneActorControl_EnterTimedState(struct ChaseActor *);
void SceneActorControl_CountFlaggedFrames(struct ChaseActor *);
void SceneActorControl_HideOffscreen(struct ChaseActor *);
static void *sSpiderCallbacks294[] = {
    SceneActorControl_EnterTimedState,
    SceneActorControl_CountFlaggedFrames,
    SceneActorControl_HideOffscreen,
};

void Spider_InstallBehaviorTables(struct ChaseActor *actor)
{
    actor->base.actionCallbacks = sSpiderActionHandlers;
    actor->base.withdrawnCallbacks = sSpiderCallbacks294;
}

union SpiderColliderVector {
    struct ContactPackedVector vector;
    u32 words[2];
};

void SceneActorCollision_InitBodyWithFlags(struct ChaseActor *, void *, void *, void (*)(void),
                                           void *, u32);

void SceneActorCollision_InitAttack(struct ChaseActor *, void *, void *, void (*)(void), u32,
                                    void *);

void Spider_OnBodyContact(struct ContactCollider *source, struct ContactCollider *body,
                          struct RoomActor *actor);

void Spider_OnAttackCollision(u8 *, struct ContactCollider *, struct ChaseActor *);

/* Body box 0xA0 x 0x80 x 0xA0 raised 0x80 (contact flags 0x510B); attack box 0x40 x 0x64 x 0x40
 * at the same height. */
void Spider_InitColliders(struct ChaseActor *actor)
{
    union SpiderColliderVector bounds, offset, attackBounds, attackOffset;
    bounds.vector.x = 0xA0;
    bounds.vector.y = 0x80;
    bounds.vector.z = 0xA0;
    offset.words[0] = 0x800000;
    offset.vector.z = 0;
    SceneActorCollision_InitBodyWithFlags(actor, &bounds, &offset, (void *)Spider_OnBodyContact,
                                          actor, 0x510B);
    attackBounds.vector.x = 0x40;
    attackBounds.vector.y = 0x64;
    attackBounds.vector.z = 0x40;
    attackOffset.words[0] = 0x800000;
    attackOffset.vector.z = 0;
    SceneActorCollision_InitAttack(actor, &attackBounds, &attackOffset,
                                   (void *)Spider_OnAttackCollision, 0, actor);
}

/* Spider_ResetRoute: tentative */

void Spider_ResetRoute(struct ChaseActor *actor)
{
    struct Spider *context = actor->base.context;
    context->wanderTimer = 0;
    context->pauseFrames = 0;
    context->flags = 0;
    SceneActorMovement_ResolveRoutePosition(actor);
    SceneActorAnimation_SelectDirectionalEntry((void *)actor, SPIDER_ANIM_IDLE);
    {
        struct SceneActorControlMotionDrawable *drawable = actor->base.drawable;
        DisplaySequence_StepState(drawable, &drawable->sequence);
    }
}

s32 SceneActorProfiles_FindOrAdd(u32, u32);

void Spider_InitProfile(struct ChaseActor *actor)
{
    actor->base.profileId = SceneActorProfiles_FindOrAdd(2, 0);
}

// confidence=low: targets player zero and starts the contact pursuit control.

s32 Nav_IsPositionInMesh(void *, struct ContactPosition *, struct ContactPosition *);

s32 Terrain_ApplyBlocked(void *, struct ContactPosition *, struct ContactPosition *);

s32 Div(s32, s32);

static inline u8 Blocked(struct ChaseActor *a)
{
    if (a) {
        u32 mask = 0x40;
        if (a->base.motionFlags & mask)
            return 1;
        mask = 0x20000;
        if (a->base.statusFlags & mask)
            return 1;
        if (a->base.health <= 0)
            return 1;
    }
    return 0;
}

void Spider_BeginPlayerPursuit(struct ChaseActor *actor)
{
    struct Spider *ctx;
    struct SceneActorChaseGroup *group;
    u8 ready;
    struct ChaseRouteProbe **mesh;
    struct ContactPosition **point;
    void *terrain;
    void *dest;
    s32 result;
    u32 motionMask;
    if (Blocked(actor))
        return;
    if (!gPlayers[0])
        return;
    ctx = actor->base.context;
    group = &actor->group;
    ready = Spider_HasFlag(ctx, SPIDER_HIDDEN);
    if (ready)
        return;
    mesh = &group->route;
    if (!Nav_IsPositionInMesh(*mesh, &actor->base.body.position,
                              (struct ContactPosition *)&gPlayers[0]->position))
        return;
    motionMask = 0x200;
    point = &group->destination;
    *(*point) = actor->base.body.position;
    (*point)->pad = ready;
    actor->base.tracking.target = &((struct SceneActorChasePlayer *)gPlayers[0])->target;
    Chase_SetState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, SPIDER_BEHAVIOR_NAVIGATE);
    SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, SPIDER_CONTROL_WALK);
    terrain = *mesh;
    dest = &actor->base.tracking.target->position;
    if (!Nav_IsPositionInMesh(terrain, &actor->base.body.position, dest)) {
        actor->base.motionFlags &= ~motionMask;
    } else {
        result = Terrain_ApplyBlocked(terrain, &actor->base.body.position, dest);
        if (result) {
            if (result != 2)
                Memory_Clear(&actor->base.body.motion, 8);
        } else {
            actor->base.motionFlags &= ~motionMask;
        }
    }
    SceneActorChase_SetBehaviorFlags(actor, 0x4010);
    actor->base.animationDurationScale = Div(64, 3);
    ctx->flags |= SPIDER_PURSUING_PLAYER;
    ctx->wanderTimer = 0;
}

void Spider_UpdatePursuitFlag(struct ChaseActor *actor)
{
    if (!SceneActor_ActionsBlocked(actor) && gPlayers[0]->controlSlot < 0) {
        struct Spider *context = actor->base.context;
        u16 *flags = &context->flags;
        u32 mask = ~SPIDER_PURSUING_PLAYER;
        *flags &= mask;
    }
}

s32 Spider_IsNearCoffin(struct ChaseActor *actor, s32 xRange, s32 zRange)
{
    struct ContactPosition *target = TetherActor_GetPosition();
    struct ContactPosition delta;
    s32 dx;
    s32 dz;
    if (!target)
        return 0;
    SceneActorTerrain_Subtract(&delta, target, &actor->base.body.position);
    dx = delta.x;
    if (dx < 0)
        dx = -dx;
    if (dx > xRange)
        return 0;
    dz = delta.z;
    if (dz < 0)
        dz = -dz;
    if (dz > zRange)
        return 0;
    return 1;
}

s32 Spider_TryRouteToCoffin(struct ChaseActor *actor)
{
    struct Spider *context = actor->base.context;
    struct SceneActorChaseGroup *group = &actor->group;
    struct ContactPosition *target;
    if (SceneActor_ActionsBlocked(actor))
        return 0;
    target = TetherActor_GetPosition();
    if (!target)
        return 0;
    if (!Chase_TryRoute(actor, group->route, &actor->base.body.position, target))
        return 0;
    context->flags |= SPIDER_TETHER_PENDING;
    SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, SPIDER_CONTROL_WALK);
    SceneActorChase_SetBehavior(actor, SPIDER_BEHAVIOR_NAVIGATE);
    actor->base.animationDurationScale = 16;
    return 1;
}

s32 TetherActor_GetParameter(void);

u32 TetherActor_IsStateOne(void);

void Spider_UpdateCoffinTimer(struct ChaseActor *actor)
{
    struct Spider *spider;
    if (actor->base.paletteOffset == 1)
        return;
    spider = actor->base.context;
    if (TetherActor_GetParameter() != -1 || !TetherActor_IsStateOne()) {
        spider->coffinTimer = 300;
        {
            u16 *flags = &spider->flags;
            s32 mask = ~SPIDER_TETHER_PENDING;
            mask &= *flags;
            *flags = mask;
        }
    } else if (spider->coffinTimer) {
        spider->coffinTimer--;
    } else {
        spider->coffinTimer = 300;
        if (!Spider_HasFlag(spider, SPIDER_TETHER_PENDING))
            Spider_TryRouteToCoffin(actor);
    }
}

static inline u8 SaveControlFlags(struct Spider *c, u16 **out, u32 m)
{
    u16 *p = &c->flags;
    u16 value = *p;
    value &= m;
    *out = p;
    if (value)
        return 1;
    return 0;
}

// confidence=low: global flag applies a temporary movement slowdown

void Spider_UpdateLightSlowdown(struct ChaseActor *actor)
{
    struct Spider *context = actor->base.context;
    u16 *flags;
    if (SceneActor_ActionsBlocked(actor))
        return;
    if (SaveControlFlags(context, &flags, SPIDER_SLOWDOWN_ENABLED)) {
        if (MonsterInit_TestWorldFlags(0x20)) {
            if (!SceneActorChase_TestField(flags, SPIDER_SLOWED)) {
                SceneActorMovement_ResolveRoutePosition(actor);
                Chase_SetBehavior(actor, SPIDER_BEHAVIOR_NAVIGATE);
                SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, SPIDER_CONTROL_WALK);
                {
                    u32 updated = *flags | SPIDER_SLOWED;
                    *flags = updated;
                }
            }
            actor->base.animationDurationScale = Div(64, 5);
        } else if (SceneActorChase_TestField(flags, SPIDER_SLOWED)) {
            SceneActorChase_ClearBits(flags, SPIDER_SLOWED);
            actor->base.animationDurationScale = 64;
        }
    }
}

// confidence=low: periodically probes a randomized heading and updates the Spider route endpoint and cooldown.

extern s16 gSineTable[];

void Spider_UpdateWanderGoal(struct ChaseActor *actor)
{
    struct Spider *context = actor->base.context;
    struct SceneActorChaseGroup *group = &actor->group;
    struct SceneActorBody *body = &actor->base.body;
    struct ContactPosition target;

    /* Both samples advance even when the next probe is still on cooldown. */
    u16 distance = (Random_NextSample() & 1023) + 256;
    u8 heading = actor->base.body.direction + ((Random_NextSample() & 127) - 63);

    if (Mod(actor->base.stateTimer, 30) == 0 && context->wanderTimer <= 0) {
        target.x = ((gSineTable[(heading + 64) & 255] * distance) >> 14) + body->position.x;
        target.y = body->position.y;
        target.z = ((gSineTable[heading] * distance) >> 14) + body->position.z;
        if (!Nav_IsPositionInMesh(group->route, &body->position, &target)) {
            if (!Spider_HasFlag(context, SPIDER_SLOWDOWN_ENABLED))
                actor->base.animationDurationScale = 64;
            SceneActorMovement_ResolveRoutePosition(actor);
            context->wanderTimer = 0;
        } else {
            actor->base.reactionStart = target;
            if ((Random_NextSample() & 3) == 0)
                actor->base.animationDurationScale = 16;
            else
                actor->base.animationDurationScale = 64;
            {
                s16 moved = Chase_TryRoute(actor, group->route, &body->position,
                                           &actor->base.reactionStart);
                if (!moved) {
                    SceneActorMovement_ResolveRoutePosition(actor);
                    context->wanderTimer = moved;
                }
            }
            if (Spider_HasFlag(context, SPIDER_SLOWED)) {
                u32 shortDelay = 60;
                context->wanderTimer = shortDelay;
            } else
                context->wanderTimer = 120;
        }
    } else if (context->wanderTimer > 0) {
        context->wanderTimer--;
    }
}

// confidence=low: starts the contact route toward the object named by field304.

void *SceneActorContacts_FindObjectById(u16);

u8 Spider_RetreatFromSpotted(struct ChaseActor *actor)
{
    struct SceneActorRegistryControlGroup *group;
    s32 result;
    if (actor->base.spottedObjectId <= 0) {
        result = 0;
    } else {
        group = &actor->group.common;
        actor->base.tracking.target =
            SceneActorContacts_FindObjectById(actor->base.spottedObjectId);
        Spider_BeginRetreat(actor, group);
        result = 1;
    }
    return result;
}

s32 Math_Atan2(s32, s32);

u8 Terrain_IsSegmentBelowHeightLimit(void *, void *, u32, u32);

static inline s32 Facing(struct ChaseActor *a, struct ContactPosition *delta)
{
    s32 direction = a->base.body.direction;
    s32 difference = Math_Atan2(delta->x, delta->z) - direction;
    if (difference > 128)
        difference -= 256;
    else if (difference < -128)
        difference += 256;
    return difference;
}

// confidence=low: detects a player in front and selects close or distant contact behavior

u8 Spider_WatchForPlayerAhead(struct ChaseActor *actor)
{
    struct SceneActorBody *body = &actor->base.body;
    struct ContactPosition delta;
    struct SceneActorChasePlayer *player;
    s32 height;
    s32 angle;
    u32 distance;
    if (!Spider_HasFlag(actor->base.context, SPIDER_PURSUING_PLAYER)) {
        if (Spider_RetreatFromSpotted(actor))
            return 1;
        if (SceneActorChase_Bits32(&gPlayers[0]->statusFlags, 0x20000))
            return 0;
    } else if (Spider_RetreatFromSpotted(actor))
        return 1;
    if (!gPlayers[0])
        return 0;
    player = (struct SceneActorChasePlayer *)gPlayers[0];
    Chase_Delta(&delta, &actor->base.body.position, &player->target.position);
    height = delta.y;
    if (height < 0)
        height = -height;
    if (height > 255)
        return 0;
    distance = (delta.x * delta.x) + (delta.z * delta.z);
    Math_Atan2(delta.x, delta.z);
    if (distance >= (actor->base.tracking.limit * 2))
        return 0;
    Chase_Delta(&delta, &actor->base.body.position, &player->target.position);
    angle = Facing(actor, &delta);
    if (angle < 0)
        angle = -angle;
    if (angle > 32)
        return 0;
    if (!Terrain_IsSegmentBelowHeightLimit(&body->position, &player->target.position, 5, 256))
        return 0;
    actor->base.tracking.target = &player->target;
    if ((s32)distance <= 0x3fff)
        Spider_BeginRetreat(actor, &actor->group.common);
    else {
        Chase_SetBehavior(actor, SPIDER_BEHAVIOR_SHOOT);
        SceneActorChase_SetControl(actor, Spider_UpdateShotWindup, SPIDER_CONTROL_SHOT_WINDUP);
    }
    return 1;
}

// confidence=low: starts close player contact when within the actor's stored distance limit

u8 Spider_WatchForNearbyPlayer(struct ChaseActor *actor)
{
    struct Spider *context = actor->base.context;
    struct SceneActorChaseGroup *group = &actor->group;
    struct SceneActorBody *body = &actor->base.body;
    struct SceneActorChasePlayer *player;
    struct ContactPosition delta;
    s32 angle;
    if (Spider_HasFlag(context, SPIDER_TETHER_PENDING))
        return 0;
    if (Spider_RetreatFromSpotted(actor))
        return 1;
    player = (struct SceneActorChasePlayer *)gPlayers[0];
    if (SceneActorChase_Bits32(&player->flags, 0x20000))
        return 0;
    if (SceneActorChase_MotionFlags(actor, SCENE_ACTOR_MOTION_GATE_CONTROL))
        return 0;
    if (actor->base.tracking.distance > actor->base.tracking.limit)
        return 0;
    Chase_Delta(&delta, &actor->base.body.position, &player->target.position);
    angle = Facing(actor, &delta);
    if (angle < 0)
        angle = -angle;
    if (angle > 32)
        return 0;
    if (!Terrain_IsSegmentBelowHeightLimit(
            &body->position, &((struct SceneActorChasePlayer *)gPlayers[0])->target.position, 5,
            256))
        return 0;
    SceneActorChase_TrackPlayer(actor);
    Spider_BeginRetreat(actor, &group->common);
    return 1;
}

struct SceneActorRoutePoint *Path_GetPointData(struct SceneActorRouteDefinition *);

static inline s32 Dot(struct ContactPosition *a, struct ContactPosition *b)
{
    return a->x * b->x + a->z * b->z;
}

// scope shape 6 (differences once low registers are set aside)

// confidence=low: aims a route cursor at the first waypoint that lies ahead of the target, else picks a random one

void Spider_SelectRouteEntryAwayFromTarget(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    struct SceneActorRegistryRoute *route = &group->homeRoute;
    u8 selected = 0;
    struct ContactPosition dir;
    struct ContactPosition delta;
    u8 angle;
    struct SceneActorRoutePoint *entry;
    s32 i;
    u8 found;

#ifdef UBFIX
    /* From Spider_UpdateRetreat or Spider_UpdateHitKnockback the spider may
     * have no target (tracking.target == NULL). The GBA then reads position.x and .z
     * from 0000000C and 00000010 in the BIOS, which return the low half of the BIOS's
     * last prefetched opcode. That is E55EC002 after an IRQ return; the solar
     * sensor's timer IRQ fires often, and a ROM probe of 3498's spiders read
     * 0xC002 for both every time (E3A02004 would follow a SWI). */
    if (actor->base.tracking.target == NULL)
        angle = Math_Atan2((s16)0xC002 - actor->base.body.position.x,
                           (s16)0xC002 - actor->base.body.position.z);
    else
#endif
        angle = Math_Atan2(actor->base.tracking.target->position.x - actor->base.body.position.x,
                           actor->base.tracking.target->position.z - actor->base.body.position.z);
    dir.x = (gSineTable[(angle + 64) & 255] * 10) >> 12;
    dir.z = (gSineTable[angle] * 10) >> 12;
    entry = Path_GetPointData(route->definition);
    found = 0;
    for (i = 0; i < route->definition->pointCount; i++) {
        delta.x = (u16)entry->x - actor->base.body.position.x;
        delta.z = (u16)entry->z - actor->base.body.position.z;
        if (Dot(&dir, &delta) < 0) {
            u32 position = *((u32 *)entry);
            if (position == *(u32 *)group->homeRoute.point)
                continue;
            selected = i;
            found = 1;
            break;
        }
        entry++;
    }

    if (!found) {
        Spider_SelectRandomEntry(&group->homeRoute);
    } else {
        route->pointIndex = selected;
        route->pointPhase = 0;
        route->point = (void *)entry;
    }
}

s32 Mod(s32, s32);

/* Moves the route to a random waypoint other than the current one. */
void Spider_SelectRandomEntry(struct SceneActorRegistryRoute *current)
{
    struct SceneActorRegistryRoute *route = current;
    struct SceneActorRoutePoint *points;
    u8 index;
    index = Mod(Random_NextSample(), current->definition->pointCount);
    if (index == current->pointIndex)
        index = Mod(index + 1, current->definition->pointCount);
    route->pointIndex = index;
    route->pointPhase = 0;
    points = Path_GetPointData(route->definition);
    route->point = (void *)(points + route->pointIndex);
}

static u16 sSpiderAnimationEvents[] = {0x1E6, 0x1E6};

s32 Spider_GetAnimationEvent(struct ChaseActor *actor)
{
    struct DisplaySequenceState *sequence =
        &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence;
    if (sequence->elapsed == 0) {
        MonsterInit_SetStatusFlags(actor, 0x10000);
        return sSpiderAnimationEvents[sequence->index & 1];
    }
    return 0;
}

s32 Spider_OnHit(struct ChaseActor *actor)
{
    if (actor->base.reactionSoundVariant == 0)
        Sound_PlaySong(0x211);
    else
        Sound_PlaySong(0x112);
    if (actor->base.hitReactionFlags & 0x40000) {
        u32 mask = 32;
        mask |= actor->base.motionFlags;
        actor->base.motionFlags = mask;
    }
    SceneActorChase_SetControl(actor, actor->base.onReaction, SPIDER_CONTROL_HIT);
    Chase_SetState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
    {
        u32 *flags = &actor->base.statusFlags;
        u32 mask = ~0x1000000;
        *flags &= mask;
    }
    {
        u16 *flags = &actor->base.reactionFlags;
        s32 mask = 0xFFFFF636;
        mask &= *flags;
        *flags = mask;
    }
    return 1;
}

u32 Spider_UpdatePreAction(struct ChaseActor *actor);

void SceneActorControl_DispatchControl(void *);

u32 Spider_OnUpdate(struct ChaseActor *actor)
{
    Spider_UpdatePreAction(actor);
    Callback_InvokeActor(actor, actor->base.stateCallbacks[actor->base.state]);
    SceneActorControl_DispatchControl(actor);
    return 1;
}

void SceneActor_UpdateBehaviorCallbacks(void *);

u32 Spider_OnSecondaryUpdate(void *actor)
{
    SceneActor_UpdateBehaviorCallbacks(actor);
    return 0;
}

void Sprite_Remove(void *);

void Anim_Remove(void *);

void Heap_Free(void *);

void TerrainOverlay_QueueRemoveActor(void *);

void SceneBody_Unregister(void *);

void Collider_Remove(void *);

void SceneActorRegistry_UnlinkActor(void *);

s32 Spider_Destroy(struct ChaseActor *actor)
{
    u8 *drawable = actor->base.drawable;
    struct SpiderShadows *shadows;

    if (actor->base.drawableKind == 0)
        Sprite_Remove(drawable);
    else
        Anim_Remove(&((struct SceneActorAnimationTileDrawable *)drawable)->tile);
    Heap_Free(drawable);
    shadows = (void *)actor->base.shadow;
    if (shadows->scaled.active)
        ScaledShadow_Destroy(&shadows->scaled);
    TerrainOverlay_QueueRemoveActor(&actor->base.body);
    SceneBody_Unregister(&actor->base.body);
    Collider_Remove(&actor->base.colliderA);
    SceneActorRegistry_UnlinkActor(actor);
    return 0;
}

void *Heap_Alloc(s32 size); /* first-fit allocation from gHeapHead; NULL on failure */

void Memory_Clear(void *dst, s32 bytes); /* zero fill (bytes, then CpuSet words) */

void SceneActorRegistry_SetObjectContext(void *, void *, s32, s32);

void SceneActorReaction_SinkAndRemove(struct ChaseActor *, s32);

u32 SceneActorReaction_OnEnemyDefault(void);

void SceneActorReaction_ResolvePlacementDamage(void);

void SceneActorScript_OnCommand(void *actor, const u16 *command);

extern SceneActorCommandHandler gMonsterBaseScriptCommands[];

void AnimData_SelectPaletteBank(void *, s32);

void SceneActorPlacement_HideActor(void *, s32);

s32 Anim_Step(void *, void *);

void SceneActorBehavior_InstallCallbackTables(void *);

void SceneActorTerrain_ReadScriptParameters(void *);

u8 SceneActorRegistry_LinkActor(void *);

void Spider_InitProfile(struct ChaseActor *actor);

u32 Spider_OnUpdate(struct ChaseActor *actor);

s32 Spider_GetAnimationEvent(struct ChaseActor *s);

void Spider_OnTurn(struct ChaseActor *actor);

void Spider_OnWalk(struct RoomActor *actor);

void Spider_OnStand(struct RoomActor *actor);

void Spider_UpdateHitKnockback(struct ChaseActor *a, s32 frame);

void Spider_OnActionEvent(void);

void Spider_InitColliders(struct ChaseActor *actor);

void Spider_InstallBehaviorTables(struct ChaseActor *actor);

s32 Spider_OnHit(struct ChaseActor *p);

void Spider_WaitForRetreatGate(struct ChaseActor *actor);

void Spider_ResetRoute(struct ChaseActor *actor);

void Spider_OnSecondaryColliderContact(void);

void Spider_UpdateDrop(struct ChaseActor *a);

void ScaledShadow_Initialize(void *, void *, s32, s32, s32, s32, s32, s32, s32, s32, s32);

void Spider_UpdateDefeat(struct ChaseActor *actor, s32 frame);

void SceneActorReaction_BeginTargetRecovery(void);

u32 Spider_OnSecondaryUpdate(void *);

s32 Spider_Destroy(struct ChaseActor *actor);

void SceneActorControl_RestoreInactiveDefaults(struct ChaseActor *);
void SceneActorPlacement_ShowActor(struct ChaseActor *, s32);
void SceneActorPlacement_ResumeResetControl(struct RoomActor *);
void SceneActorScript_ApplyRouteStartCommand(struct ChaseActor *, const u16 *);
void SceneActorScript_ApplyTargetResetCommand(struct ChaseActor *, const u8 *);
static void (*sSpiderScriptCommands[])() = {
    SceneActorControl_RestoreInactiveDefaults,
    SceneActorPlacement_HideActor,
    SceneActorPlacement_ShowActor,
    SceneActorPlacement_ResumeResetControl,
    SceneActorScript_ApplyRouteStartCommand,
    SceneActorScript_ApplyTargetResetCommand,
    Spider_BeginPlayerPursuit,
};

static inline void MonsterInit_EnableInitialFlags(struct ChaseActor *actor)
{
    MonsterInit_SetTargetingFlags(&actor->base.tracking, 1);
    MonsterInit_SetBehaviorFlags(actor, 0x400000);
    MonsterInit_SetStatusFlags(actor, 8);
}

static inline void MonsterInit_InstallCompletionCallbacks(struct ChaseActor *actor)
{
    actor->base.onMessage = SceneActorScript_OnCommand;
    actor->base.update = (SceneActorResultCallback)Spider_OnSecondaryUpdate;
    actor->base.destroy = (SceneActorResultCallback)Spider_Destroy;
}

static inline void Spider_InstallContact(struct ChaseActor *actor,
                                         struct SceneActorChaseGroup *group)
{
    MonsterInit_WriteDataPointer(&actor->base.commandTable.opaque, sSpiderScriptCommands);
    group->common.gate.control = Spider_WaitForRetreatGate;
    if (MonsterInit_GetPaletteOffset(actor) == 0)
        MonsterInit_WriteContactPredicate(&actor->base.contactQuery.predicate,
                                          Spider_WatchForNearbyPlayer);
    else
        MonsterInit_WriteContactPredicate(&actor->base.contactQuery.predicate,
                                          Spider_WatchForPlayerAhead);
}

/* Creation: keyword 'f' hangs the spider that high to drop (Spider_UpdateDrop), 'T' lets world
 * flag 0x20 slow it (Spider_UpdateLightSlowdown), 'S' hides it. Palette variant 0 only retreats
 * from a nearby player; the others also shoot from range (Spider_WatchForPlayerAhead). */
s32 Spider_Init(void *object)
{
    struct Spider *spider = object;
    struct ChaseActor *actor = object;
    struct SceneActorChaseGroup *group = &spider->chase.group;
    u32 zero; // concession-ok(const-local): CpuSet reads this source word for a fixed position fill.
    struct ContactPosition origin;
    u32 deferred;
    s32 dropHeight;

    spider->flags = 0;
    SceneActorRegistry_SetObjectContext(actor, actor, 0, 1);
    MonsterInit_SetCategory(actor, MONSTER_CATEGORY_SPIDER);
    Spider_InitProfile(actor);
    if (MonsterInit_GetDrawableKind(actor) == 0) {
        u8 *heap;
        actor->base.drawable = Heap_Alloc(0x5C);
        Memory_Clear(actor->base.drawable, 0x5C);
        heap = MonsterInit_Drawable(actor);
        MonsterInit_InitializeSprite(heap, 0x528F, 0xB6EE);
        if (MonsterInit_GetCategory(actor) == 0x11 || MonsterInit_GetCategory(actor) == 0x17)
            heap[7] = 1;
        actor->base.body.direction = 0;
    } else {
        u8 *heap;
        actor->base.drawable = Heap_Alloc(0x80);
        Memory_Clear(actor->base.drawable, 0x80);
        heap = MonsterInit_Drawable(actor);
        MonsterInit_ClearPosition(&zero, &origin);
        MonsterInit_InitializeWidget(heap, 0xCB05, 0x528F, &origin);
        actor->base.animationIndex = 0xFF;
    }
    MonsterInit_InitializePursuitBody(actor, &zero);
    MonsterInit_ReadPalette(actor, 0xC8, 0x192);
    Spider_InitColliders(actor);
    dropHeight = Script_GetKeywordValue('f', 0);
    if (Script_GetKeywordValue('T', 0))
        spider->flags |= SPIDER_SLOWDOWN_ENABLED;
    MonsterInit_InstallAnimationCallbacks(
        actor, Spider_OnUpdate, Spider_GetAnimationEvent, Spider_OnTurn,
        Spider_OnWalk, Spider_OnStand, Spider_OnActionEvent,
        Spider_UpdateHitKnockback, Spider_UpdateDefeat, SceneActorReaction_OnEnemyDefault, 0,
        Spider_RetreatFromSpotted, SceneActorReaction_ResolvePlacementDamage,
        Spider_OnHit);
    MonsterInit_InitializeGroupWithBounds(
        group, &spider->routeProbe, &spider->destination, Spider_OnSecondaryColliderContact, 0,
        SceneActorReaction_BeginTargetRecovery, 0, 1, &actor->base.body);
    SceneActorMovement_ResolveRoutePosition(actor);
    MonsterInit_SetRouteReset(actor, Spider_ResetRoute);
    MonsterInit_SetReactionGate(actor, 0);
    Spider_InstallContact(actor, group);
    MonsterInit_EnableInitialFlags(actor);
    SceneActorTerrain_ReadScriptParameters(actor);
    MonsterInit_ReadInitialMode(actor);
    deferred = 0;
    if (MonsterInit_TestMotionFlags(actor, 4)) {
        MonsterInit_SetStatusFlags(actor, 0x2000);
        deferred = 1;
    }
    if (deferred != 1) {
        MonsterInit_SetState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, 0);
        SceneActorChase_SetControl(actor, MonsterInit_GetStandingControl(actor), SPIDER_CONTROL_STANDING);
    }
    MonsterInit_InitializeRegion(actor);
    if (MonsterInit_TestMotionFlags(actor, 0x40))
        MonsterInit_MaskColliderFlags(&actor->base.colliderA, ~0x100);
    if (Script_GetKeywordValue('S', 0) != 0 || !MonsterInit_IsInCurrentRegion(actor))
        SceneActorPlacement_HideActor(actor, 0);
    SceneActorAnimation_SelectDirectionalEntry(actor, SPIDER_ANIM_IDLE);
    if (MonsterInit_GetDrawableKind(actor) == 0)
        DisplaySequence_Step(actor->base.drawable);
    else
        Anim_Step(&((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile,
                  actor->base.drawable);
    MonsterInit_ClearReceiver(actor);
    SceneActorBehavior_InstallCallbackTables(actor);
    Spider_InstallBehaviorTables(actor);
    if (dropHeight != 0) {
        actor->base.heightOffset = dropHeight;
        actor->base.bounceTenths = 2;
        SceneActorChase_SetControl(actor, Spider_UpdateDrop, SPIDER_CONTROL_DROP);
        MonsterInit_SetState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
        ScaledShadow_Initialize(&((struct SpiderShadows *)actor->base.shadow)->scaled, &actor->base.body.position, 0x40, 0x10, 0x60,
                                0x64, 0xA00, 1, 5, 1, 0);
        spider->flags |= SPIDER_HIDDEN;
    } else {
        SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAlternateAfterDelay, SPIDER_CONTROL_DELAYED_RESTORE);
        SceneActorDelay_Prepare(&group->response, actor->base.onAlternateEntry, SPIDER_BEHAVIOR_NAVIGATE, 60);
    }
    spider->coffinTimer = 300;
    MonsterInit_SaveControl(MonsterInit_SavedControlOf(actor), actor);
    MonsterInit_InstallCompletionCallbacks(actor);
    if (!SceneActorRegistry_LinkActor(actor))
        return -1;
    return 0;
}

s32 Spider_Init(void *);

void Spider_Create(void)
{
    void *spider = Heap_Alloc(sizeof(struct Spider));
    if (spider != 0) {
        Memory_Clear(spider, sizeof(struct Spider));
        if (Spider_Init(spider) < 0) {
            Spider_Destroy(spider);
            Heap_Free(spider);
        }
    }
}
