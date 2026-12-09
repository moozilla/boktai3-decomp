#include "global.h"
#include "objects/dungeon_prop/orbit_motion.h"
/* Math_BlendAngleWithTableFactor: Wraps the angle near its target then blends using the indexed table factor */

extern const s16 gScalarApproachFactors[];

static inline s32 AngleNear(s32 angle, s32 ref)
{
    s16 d = (angle - ref) & 0xff;
    if (d > 128)
        d -= 256;
    return ref + d;
}

s32 Math_BlendAngleWithTableFactor(s32 angle, s32 target, s32 t)
{
    s32 cur;
    s32 factor;
    if (t > 15)
        t = 15;
    factor = gScalarApproachFactors[t];
    cur = AngleNear(angle, target);
    if (factor == 0)
        return target;
    return (target - cur) * scale8(factor) + cur;
}
