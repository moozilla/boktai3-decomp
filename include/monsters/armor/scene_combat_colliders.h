#ifndef GUARD_SCENE_COMBAT_COLLIDERS_H
#define GUARD_SCENE_COMBAT_COLLIDERS_H

#include "monsters/armor/scene_combat_actor.h"

/* contact_collider.h has the setter; the combat actor's colliders also clear reaction flags. */
static inline void ContactCollider_ClearReactionFlags(struct ContactCollider *collider, u32 bits)
{
    u32 mask = ~bits;
    collider->reactionFlags &= mask;
}

/* Collider zero is the attack collider. These profiles leave it inactive: colliders one to
 * three lose the disable bit (collider flag 4) and collider zero gets it. */
static inline void ActorController_SelectDefenseColliders(struct SceneCombatActor *actor)
{
    struct ContactCollider *attack;

    ContactCollider_ClearFlags(&actor->colliderGroup.colliders[2], CONTACT_COLLIDER_DISABLED);
    ContactCollider_ClearFlags(&actor->colliderGroup.colliders[1], CONTACT_COLLIDER_DISABLED);
    ContactCollider_ClearFlags(&actor->colliderGroup.colliders[3], CONTACT_COLLIDER_DISABLED);
    attack = &actor->colliderGroup.colliders[0];
    attack->flags |= CONTACT_COLLIDER_DISABLED;
}

/* The walk and layered animations enable player targeting and use the defense colliders. */
static inline void SceneCombatActor_SelectFirstCollider(struct SceneCombatActor *actor)
{
    ActorController_SelectDefenseColliders(actor);
    MotionTarget_ClearFlag(&actor->colliderGroup.motionTarget, MOTION_TARGET_UNAVAILABLE);
}

/* The same, and the actor leaves strafe mode (flags bit 0x20, which the strafe motions set). */
static inline void SceneCombatActor_SelectFirstColliderNoStrafe(struct SceneCombatActor *actor)
{
    SceneCombatActor_SelectFirstCollider(actor);
    actor->flags &= ~0x20;
}

/* The break-apart attack keeps only collider zero active, disables player targeting
 * and ends strafe mode. */
static inline void SceneCombatActor_SelectAttackCollider(struct SceneCombatActor *actor)
{
    struct ContactCollider *collider;

    collider = &actor->colliderGroup.colliders[2];
    collider->flags |= CONTACT_COLLIDER_DISABLED;
    collider = &actor->colliderGroup.colliders[1];
    collider->flags |= CONTACT_COLLIDER_DISABLED;
    collider = &actor->colliderGroup.colliders[3];
    collider->flags |= CONTACT_COLLIDER_DISABLED;
    ContactCollider_ClearFlags(&actor->colliderGroup.colliders[0], CONTACT_COLLIDER_DISABLED);
    MotionTarget_SetFlag(&actor->colliderGroup.motionTarget, MOTION_TARGET_UNAVAILABLE);
    actor->flags &= ~0x20;
}

#endif
