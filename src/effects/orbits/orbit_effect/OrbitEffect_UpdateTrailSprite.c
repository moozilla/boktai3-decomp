#include "global.h"
#include "engine/engine.h"
#include "engine/math/math_shift.h"
#include "objects/sun_orb/sun_orb_effect.h"

void OrbitEffect_UpdateTrailSprite(struct OrbitTrailSprite *trail)
{
    u32 age = trail->age + 1;
    s32 radius = 0;

    trail->age = age;
    if ((u16)age <= 15) {
        s32 x = abs(trail->position.x - trail->target->x);
        s32 z = abs(trail->position.z - trail->target->z);

        if (x > 127 || z > 127) {
            radius = (trail->radius * (16 - trail->age)) >> 4;
            trail->angle = (trail->angle + 1) & 255;
            trail->position.x =
                trail->target->x +
                Math_ShiftTowardZero(gUnk_086149C4[(trail->angle + 64) & 255] * radius, 12);
            trail->position.z =
                trail->target->z +
                Math_ShiftTowardZero(gUnk_086149C4[trail->angle & 255] * radius, 12);
            return;
        }
    }
    trail->active = radius;
    trail->flags |= 1;
}
