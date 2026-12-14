#ifndef GUARD_POLAR_INTERPOLATION_H
#define GUARD_POLAR_INTERPOLATION_H

#include "global.h"
#include "engine/math/scene_vec.h"

/* Moves a point toward a target in polar form around center. Angles and radii
 * have eight fractional bits. */
struct PolarInterp {
    u8 unknown0[4];
    s32 angle, targetAngle, startAngle;
    s32 radius, targetRadius, startRadius;
    u16 time, duration;
    struct ContactPosition center; /* 0x20 */
    struct ContactPosition target; /* 0x28 */
};

#endif
