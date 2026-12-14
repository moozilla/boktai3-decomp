#ifndef GUARD_SCENE_VEC_POLAR_H
#define GUARD_SCENE_VEC_POLAR_H

#include "engine/math/scene_vec.h"

extern s16 gSineTable[];

static inline s32 SceneVec_TruncateComponent(s32 value)
{
    return value >= 0 ? value >> 12 : -(-value >> 12);
}

static inline void SceneVec_SetPolarXZ(struct ContactPosition *out, s32 angle, s32 radius)
{
    out->x = SceneVec_TruncateComponent(gSineTable[(angle + 64) & 255] * radius);
    out->y = 0;
    out->z = SceneVec_TruncateComponent(gSineTable[angle & 255] * radius);
}

#endif
