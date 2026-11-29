#include "global.h"
#include "link/serial/polar_interpolation.h"

void Math_GetTargetAngleAndDistance(struct PolarInterp *, struct SceneVec *, u8 *, u16 *);

void sub_082222BC(struct PolarInterp *interp, struct SceneVec *target, s32 duration)
{
    u8 angle;
    u16 distance;
    s32 targetAngle;
    s32 delta;
    struct SceneVec *saved = &interp->target;
    *saved = *target;
    Math_GetTargetAngleAndDistance(interp, saved, &angle, &distance);
    targetAngle = angle << 8;
    interp->targetAngle = targetAngle;
    interp->targetRadius = distance << 8;
    interp->time = 0;
    interp->duration = duration;
    delta = targetAngle - interp->angle;
    if ((delta < 0 ? -delta : delta) > 0x8000) {
        if (delta < 0)
            delta += 0x10000;
        else
            delta += -0x10000;
        interp->targetAngle = interp->angle + delta;
    }
    interp->startAngle = interp->angle;
    interp->startRadius = interp->radius;
}
