#ifndef GUARD_ACTOR_POOL_H
#define GUARD_ACTOR_POOL_H

#include "engine/engine.h"
#include "scene/collision/scene_body_api.h"
#include "scene/motion/scene_facing.h"
#include "engine/video/display_animation.h"
#include "player/player.h"
#include "scene/actor/scene_actor_components.h"
#include "scene/collision/contact_collider.h"

/* Common pooled actor; behavior-specific storage follows this header. */
struct PooledActor {
    struct SceneActorBody body;
    u8 unknown48[4];
    s32 health;
    u32 flags;
    u32 frameFlags;
    s32 pendingDamage;
    u32 damageSource, attackFlags;
    u16 effectTimer;
    u16 reaction;
    u32 paletteBank;
    struct ContactCollider hitSensor, bodyCollider;
    void (*update)(void *);
    void (*destroy)(void *);
    void (*actionCallback)(void *, int);
    s32 (*selectAction)(void *);
    s32 (*handleDamage)(void *);
    u16 state, currentAction;
    u8 stateChanged, actionChanged;
    u16 pendingAction;
    u32 stateTicks, actionTicks;
    u32 targetRangeSquared;
    u8 targetArc;
    u8 unknown13D[3];
    u32 targetDistanceSquared;
    s8 targetAngleDelta;
    s8 targetIndex;
    u8 targetCount, updateSlot;
    s32 maxHealth;
    /* keyword 'S', in this order (defaults 10, 50, 20, 10, 0, 0, 0, 0): the body and hit-sensor
     * colliders' Collider_SetBodyProperties / Collider_SetAttackProperties arguments */
    u32 bodyPower;
    u32 attackPower, attackKnockback, attackInvincibilityFrames, attackRewardFlags;
    u32 attackReactionFlags;
    u32 bodyReactionFlags, bodyRewardFlags;
    u32 action;
    u32 actionParameters[4];
    u8 facing4, facing8;
    u8 unknown182[2];
    struct DisplayAnimation drawable;
    struct PooledActor *next, *previous;
};

/* Pooled actor flags: bit 0 removal requested, bit 1 drawable shown, bit 2 hit sensor active,
 * bit 3 body collider active. */
static inline void PooledActor_SetFlags(struct PooledActor *actor, u32 mask)
{
    actor->flags |= mask;
}

static inline u32 PooledActor_TestFlags(struct PooledActor *actor, u32 mask)
{
    return actor->flags & mask;
}

struct ActorPoolManager {
    struct Task task;
    struct SceneActorBody *targets[4];
    struct PooledActor *head;
    u32 ticks, updateSlot, serial;
};

struct ActorPoolManager *ActorPool_GetManager(void);
int ActorPool_LinkObject(struct ActorPoolManager *, struct PooledActor *);
int ActorPool_UnlinkObject(struct ActorPoolManager *, struct PooledActor *);
void ActorPool_RefreshTargets(struct ActorPoolManager *);
int ActorPool_UpdateCallback(struct ActorPoolManager *);
int ActorPool_DestroyCallback(struct ActorPoolManager *);
int ActorPool_InitManager(struct ActorPoolManager *);
struct ActorPoolManager *ActorPool_CreateManager(void);
struct PooledActor *ActorPool_AllocObject(int);

void Actor_RequestRemoval(struct PooledActor *);
void Actor_InitEntity(struct PooledActor *, u32, u32, const struct ContactPosition *);
void Actor_SetFacingAngle(struct PooledActor *, int);
void Actor_SetLifecycleCallbacks(struct PooledActor *, void (*)(void *), void (*)(void *));
void Actor_SetHealthLimits(struct PooledActor *, u32, u32);
void Actor_SetHealth(struct PooledActor *, int);
void Actor_SubtractHealth(struct PooledActor *, s32);
void Actor_CapturePendingHit(struct PooledActor *, struct ContactCollider *,
                             struct ContactCollider *);
void Actor_ClearPendingHit(struct PooledActor *);
void Actor_InitHitSensor(struct PooledActor *, void *, void *, void *);
void Actor_InitBodyCollider(struct PooledActor *, void *, void *, void *);
struct SceneActorBody *Actor_GetPartyTarget(u32);
int Actor_FindTargetInFacingArc(struct PooledActor *);
void Actor_RefreshTarget(struct PooledActor *);
void Actor_UpdateSelectedTarget(struct PooledActor *);
void Actor_StepFacingAngle(struct PooledActor *);
void Actor_SetActionParameters(struct PooledActor *, u32, s32, u32 *);
void Collider_SetAttackProperties(void *, u32, u32, u32, u32, u32);
void Collider_SetBodyProperties(void *, u32, u32, u32);

#endif
