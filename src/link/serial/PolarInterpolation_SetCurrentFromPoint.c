#include "global.h"
#include "link/serial/polar_interpolation.h"

void Math_GetTargetAngleAndDistance(struct PolarInterp *, struct ContactPosition *, u8 *, u16 *);

void PolarInterpolation_SetCurrentFromPoint(struct PolarInterp *interp,
                                            struct ContactPosition *point)
{
    u8 angle;
    u16 distance;
    Math_GetTargetAngleAndDistance(interp, point, &angle, &distance);
    interp->angle = angle << 8;
    interp->radius = distance << 8;
}
