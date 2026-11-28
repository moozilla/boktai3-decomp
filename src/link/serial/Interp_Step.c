#include "global.h"
#include "link/serial/polar_interpolation.h"
s32 Div(s32, s32);
void Orbit_OffsetFromAngle(struct PolarInterp *, void *, u32, u32);

u32 Interp_Step(struct PolarInterp *interp, void *out)
{
    s32 remaining;
    if (interp->duration != 0) {
        interp->time++;
        if (interp->time > interp->duration)
            return 1;
        remaining = interp->duration - interp->time;
        interp->angle = Div(interp->startAngle * remaining + interp->targetAngle * interp->time,
                            interp->duration);
        interp->radius = Div(interp->startRadius * remaining + interp->targetRadius * interp->time,
                             interp->duration);
        if (interp->angle < 0)
            interp->angle += 0x10000;
        interp->angle &= 0xffff;
        Orbit_OffsetFromAngle(interp, out, (u32)interp->angle >> 8, (u16)(interp->radius >> 8));
        return 0;
    }
    return 1;
}
