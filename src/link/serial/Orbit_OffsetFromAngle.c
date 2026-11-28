#include "objects/dungeon_prop/orbit_motion.h"
#include "link/serial/polar_interpolation.h"
/* Orbit_OffsetFromAngle: Writes a point on the horizontal circle around the interpolation center
   at the given angle and radius */

void Orbit_OffsetFromAngle(struct PolarInterp *interp, struct OrbitVector *out, u8 angle,
                           u16 radius)
{
    struct OrbitVector offset;
    polar(&offset, angle, radius);
    out->x = interp->center.x + offset.x;
    out->y = interp->center.y + offset.y;
    out->z = interp->center.z + offset.z;
}
