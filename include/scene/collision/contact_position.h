#ifndef GUARD_CONTACT_POSITION_H
#define GUARD_CONTACT_POSITION_H

#include "global.h"

struct ContactPosition {
    s16 x, y, z, pad;
} __attribute__((aligned(4)));

static inline void ContactPosition_Set(struct ContactPosition *position, s32 x, s32 y, s32 z)
{
    position->x = x;
    position->y = y;
    position->z = z;
}

#endif
