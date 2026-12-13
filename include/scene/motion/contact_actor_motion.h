#ifndef GUARD_CONTACT_ACTOR_MOTION_H
#define GUARD_CONTACT_ACTOR_MOTION_H

#include "engine/engine.h"
#include "scene/collision/contact_actor.h"
#include "scene/motion/contact_position_motion.h"

void ContactActor_SetDirectionalSequence(struct ContactActorPool *, struct ContactActor *, u32);

static inline u32 ContactPosition_DirectionTo(const struct ContactPosition *from,
                                              const struct ContactPosition *to)
{
    return Math_Atan2(to->x - from->x, to->z - from->z);
}

static inline s32 ContactPosition_DistanceSquaredXZ(const struct ContactPosition *a,
                                                    const struct ContactPosition *b)
{
    s32 dx = a->x - b->x;
    s32 dz = a->z - b->z;
    return dx * dx + dz * dz;
}

#endif
