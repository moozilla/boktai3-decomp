#ifndef GUARD_SCENE_ACTOR_COLLISION_H
#define GUARD_SCENE_ACTOR_COLLISION_H
#include "scene/actor/scene_actor_registry.h"
void Collider_SetBodyProperties(void *, u16, u32, u32);
void Collider_SetAttackProperties(void *, u32, u32, u32, u32, u32);
/* The body stats from keyword 'A' (RoomActor.bodyPower, bodyAttributes, bodyWeakness), which
 * SceneActorCollision_InitBody gives colliderA. Only the Axe reads them through these
 * accessors, for its two extra body colliders (Axe_InitColliders): written there as plain
 * member reads, or as locals in either order, the unit no longer matches (agbcc assigns the
 * loop's spill slots in another order), so the accessors stay, visible here. Its attack
 * colliders read RoomActor.attacks directly. */
static inline u16 SceneActorCollision_BodyPower(struct ChaseActor *actor)
{
    return actor->base.bodyPower;
}
static inline u32 SceneActorCollision_BodyAttributes(struct ChaseActor *actor)
{
    return actor->base.bodyAttributes;
}
static inline u32 SceneActorCollision_BodyWeakness(struct ChaseActor *actor)
{
    return actor->base.bodyWeakness;
}
#endif
