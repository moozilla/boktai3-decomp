#ifndef GUARD_SCENE_VEC_H
#define GUARD_SCENE_VEC_H

#include "global.h"
#include "scene/collision/contact_position.h"

/* The game has one 3D vector of s16 coordinates (x, y, z and a pad halfword), struct
 * ContactPosition. Positions, velocities and sizes all use it; a scene body's position and the
 * player's position are the same type, so one can be copied into the other. */
static inline void SceneVec_Copy(struct ContactPosition *out, const struct ContactPosition *in)
{
    *out = *in;
}

#endif
