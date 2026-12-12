#ifndef GUARD_CONTACT_POSITION_MOTION_H
#define GUARD_CONTACT_POSITION_MOTION_H

#include "scene/collision/contact_position.h"

extern s16 gSineTable[];

static inline s32 SceneActor_ChargeComponent(s32 value)
{
    return value >= 0 ? value >> 12 : -(-value >> 12);
}

static inline void ContactPosition_SetPolarOffset(struct ContactPosition *out, u32 angle,
                                                  s32 radius)
{
    out->x = SceneActor_ChargeComponent(gSineTable[(angle + 64) & 255] * radius);
    out->y = 0;
    out->z = SceneActor_ChargeComponent(gSineTable[angle & 255] * radius);
}

static inline void ContactPosition_AddOffset(struct ContactPosition *out,
                                             const struct ContactPosition *a,
                                             const struct ContactPosition *b)
{
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}

#endif
