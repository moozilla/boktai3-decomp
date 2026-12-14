#ifndef GUARD_SCENE_ACTOR_COLLISION_H
#define GUARD_SCENE_ACTOR_COLLISION_H
#include "scene/actor/scene_actor_registry.h"
void Collider_SetBodyProperties(void *, u16, u32, u32);
void Collider_SetAttackProperties(void *, u32, u32, u32, u32, u32);
/* Keyword 'A' gives the body collider its power (RoomActor.field9E), reaction flags
 * (fieldA2) and reward flags (fieldA4); keyword 'a' gives the four attack records
 * (RoomActor.attacks: power, knockback power, reaction flags, invincibility frames).
 * Scene's SceneActorCollision_Init* read the members directly. These readers keep the old
 * names (numbered after the collider offsets they fill) for src/monsters/axe/axe.c only. */
static inline u16 SceneActorCollision_ReadBodyField3C(struct ChaseActor *actor)
{
    return actor->base.field9E;
}
static inline u32 SceneActorCollision_ReadBodyReactionFlags(struct ChaseActor *actor)
{
    return actor->base.fieldA2;
}
static inline u32 SceneActorCollision_ReadBodyField34(struct ChaseActor *actor)
{
    return actor->base.fieldA4;
}
static inline u16 SceneActorCollision_ReadAttackField3C(struct ChaseActor *actor, u32 index)
{
    return actor->base.attacks.first[index];
}
static inline u16 SceneActorCollision_ReadAttackField40(struct ChaseActor *actor, u32 index)
{
    return actor->base.attacks.second[index];
}
static inline u32 SceneActorCollision_ReadAttackReactionFlags(struct ChaseActor *actor, u32 index)
{
    return actor->base.attacks.flags[index];
}
static inline u16 SceneActorCollision_ReadAttackField44(struct ChaseActor *actor, u32 index)
{
    return actor->base.attacks.parameter[index];
}
#endif
