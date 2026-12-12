#ifndef GUARD_CONTACT_ACTOR_MOTION_H
#define GUARD_CONTACT_ACTOR_MOTION_H

#include "engine/engine.h"
#include "scene/collision/contact_actor.h"
#include "scene/motion/scene_actor_charge_offset.h"

void ContactActor_SetDirectionalSequence(struct ContactActorPool *, struct ContactActor *, u32);

static inline u32 ContactPosition_DirectionTo(const struct ContactPosition *from,
                                              const struct ContactPosition *to)
{
    return Math_Atan2(to->x - from->x, to->z - from->z);
}

/* The caller supplies a direction in the range 0..255. */
static inline void ContactPosition_SetPolarOffset(struct ContactPosition *out, u32 angle,
                                                  s32 radius)
{
    out->x = SceneActor_ChargeComponent(gSineTable[(angle + 64) & 255] * radius);
    out->y = 0;
    out->z = SceneActor_ChargeComponent(gSineTable[angle] * radius);
}

static inline void ContactPosition_AddOffset(struct ContactPosition *out,
                                             const struct ContactPosition *base,
                                             const struct ContactPosition *delta)
{
    out->x = base->x + delta->x;
    out->y = base->y + delta->y;
    out->z = base->z + delta->z;
}

static inline s32 ContactPosition_DistanceSquaredXZ(const struct ContactPosition *a,
                                                    const struct ContactPosition *b)
{
    s32 dx = a->x - b->x;
    s32 dz = a->z - b->z;
    return dx * dx + dz * dz;
}

#endif
