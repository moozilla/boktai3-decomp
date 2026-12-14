#include "scene/actor/actor_pool.h"

void Actor_RequestRemoval(struct PooledActor *actor)
{
    PooledActor_SetFlags(actor, 1);
}

void Actor_InitEntity(struct PooledActor *actor, u32 id, u32 direction,
                      const struct ContactPosition *position)
{
    SceneBody_Init(&actor->body, id, position, (u8)direction, 7, actor);
}

void Actor_SetFacingAngle(struct PooledActor *actor, int angle)
{
    actor->body.direction = angle;
    actor->facing8 = SceneFacing_EightWay(angle);
    actor->facing4 = SceneFacing_FourWay(angle);
}

void Actor_SetLifecycleCallbacks(struct PooledActor *actor, void (*update)(void *),
                                 void (*destroy)(void *))
{
    actor->update = update;
    actor->destroy = destroy;
}

void Actor_SetHealthLimits(struct PooledActor *actor, u32 maximum, u32 health)
{
    actor->maxHealth = maximum;
    Actor_SetHealth(actor, health);
}

void Actor_SetHealth(struct PooledActor *actor, int health)
{
    actor->health = health;
    if (health < 0)
        actor->health = 0;
    else if (health > actor->maxHealth)
        actor->health = actor->maxHealth;
}

void Actor_SubtractHealth(struct PooledActor *actor, s32 damage)
{
    actor->health -= damage;
    if (actor->health < 0)
        actor->health = 0;
}

void Actor_CapturePendingHit(struct PooledActor *actor, struct ContactCollider *self,
                             struct ContactCollider *other)
{
    if (!actor->pendingDamage) {
        actor->pendingDamage = other->cost;
        actor->damageSource = self->statRewardFlags;
        actor->attackFlags = self->reactionFlags;
        actor->reaction = self->responseValue;
    }
}

void Actor_ClearPendingHit(struct PooledActor *actor)
{
    actor->pendingDamage = 0;
    actor->damageSource = 0;
    actor->attackFlags = 0;
}

void Actor_InitHitSensor(struct PooledActor *actor, void *size, void *offset, void *callback)
{
    Collider_Init(&actor->hitSensor, 0, 0x2001, 0, 16, size, offset);
    Collider_SetPosition(&actor->hitSensor, &actor->body.position, 0);
    Collider_SetCallback(&actor->hitSensor, callback, actor);
    Collider_SetAttackProperties(&actor->hitSensor, actor->attackPower, actor->attackKnockback,
                                 actor->attackRewardFlags, actor->attackReactionFlags,
                                 actor->attackInvincibilityFrames);
    PooledActor_SetFlags(actor, 4);
}

void Actor_InitBodyCollider(struct PooledActor *actor, void *size, void *offset, void *callback)
{
    Collider_Init(&actor->bodyCollider, 0, 0x4001, 0, 16, size, offset);
    Collider_SetPosition(&actor->bodyCollider, &actor->body.position, 0);
    Collider_SetCallback(&actor->bodyCollider, callback, actor);
    Collider_SetBodyProperties(&actor->bodyCollider, actor->bodyPower, actor->bodyReactionFlags,
                               actor->bodyRewardFlags);
    Collider_Refresh(&actor->bodyCollider);
    PooledActor_SetFlags(actor, 8);
}

struct SceneActorBody *Actor_GetPartyTarget(u32 slot)
{
    struct ActorPoolManager *manager = ActorPool_GetManager();
    if (!manager)
        return 0;
    return manager->targets[slot];
}

int Actor_FindTargetInFacingArc(struct PooledActor *actor)
{
    int i;
    if (!ActorPool_GetManager())
        return -1;
    for (i = 0; i < (s8)actor->targetCount; i++) {
        struct SceneActorBody *target = Actor_GetPartyTarget(i);
        if (target) {
            struct ContactPosition *from = &actor->body.position;
            struct ContactPosition *to = &target->position;
            s8 angle = Math_Atan2(to->x - from->x, to->z - from->z);
            int facing = actor->body.direction;
            u8 delta = facing - angle;
            int magnitude = (s8)delta;
            if (magnitude < 0)
                magnitude = -magnitude;
            if (magnitude <= actor->targetArc) {
                int dx = to->x - from->x;
                int dz = to->z - from->z;
                u32 distance = dx * dx + dz * dz;
                if (distance <= actor->targetRangeSquared) {
                    actor->targetAngleDelta = delta;
                    actor->targetDistanceSquared = distance;
                    return i;
                }
            }
        }
    }
    return -1;
}

void Actor_RefreshTarget(struct PooledActor *actor)
{
    struct SceneActorBody *target;
    if (actor->targetIndex < 0)
        return;
    target = Actor_GetPartyTarget(actor->targetIndex);
    if (target) {
        struct ContactPosition *from = &actor->body.position;
        struct ContactPosition *to = &target->position;
        s8 angle = Math_Atan2(to->x - from->x, to->z - from->z);
        int facing = actor->body.direction;
        u8 delta = facing - angle;
        int dx = to->x - from->x;
        int dz = to->z - from->z;
        u32 distance = dx * dx + dz * dz;
        int magnitude = (s8)delta;
        if (magnitude < 0)
            magnitude = -magnitude;
        if (magnitude <= actor->targetArc && distance <= actor->targetRangeSquared) {
            actor->targetAngleDelta = delta;
            actor->targetDistanceSquared = distance;
        } else
            actor->targetIndex = -1;
    } else
        actor->targetIndex = -1;
}

void Actor_UpdateSelectedTarget(struct PooledActor *actor)
{
    struct ActorPoolManager *manager = ActorPool_GetManager();
    int selected = 0;
    if (manager->updateSlot == actor->updateSlot)
        selected = 1;
    if (selected) {
        if (actor->targetIndex >= 0)
            Actor_RefreshTarget(actor);
        else
            actor->targetIndex = Actor_FindTargetInFacingArc(actor);
    }
}

void Actor_StepFacingAngle(struct PooledActor *actor)
{
    if (actor->targetIndex >= 0) {
        int angle;
        if (actor->targetAngleDelta > 3)
            angle = actor->body.direction + 4;
        else if (actor->targetAngleDelta <= -4)
            angle = actor->body.direction - 4;
        else
            angle = actor->targetAngleDelta + actor->body.direction;
        Actor_SetFacingAngle(actor, angle);
    }
}

void Actor_SetActionParameters(struct PooledActor *actor, u32 value, s32 count, u32 *src)
{
    s32 i;
    actor->action = value;
    for (i = 0; i < count; i++)
        actor->actionParameters[i] = src[i];
}
