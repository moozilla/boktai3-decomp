#include "global.h"
#include "engine/engine.h"
#include "engine/math/math_shift.h"
#include "objects/sun_orb/sun_orb_effect.h"

s32 Math_Atan2(s32, s32);
static inline void Polar(struct OrbitEffectPosition *v, s32 angle, s32 speed)
{
    v->x = Math_ShiftTowardZero(gUnk_086149C4[(angle + 64) & 255] * speed, 12);
    v->y = 0;
    v->z = Math_ShiftTowardZero(gUnk_086149C4[angle & 255] * speed, 12);
}

// confidence=low: advances a timed trail toward the owning effect's current position.
void OrbitEffect_UpdateHomingTrail(struct OrbitTrailSprite *trail, void *resource)
{
    if (++trail->age < 32) {
        s32 x = abs(trail->position.x - trail->target->x);
        s32 z = abs(trail->position.z - trail->target->z);

        if (x <= 63 && z <= 63) {
            trail->active = 0;
            trail->flags |= 1;
            return;
        }
        if (!(trail->age & 3)) {
            struct OrbitEffectPosition velocity;
            s8 heading = Math_Atan2(trail->target->x - trail->position.x,
                                    trail->target->z - trail->position.z);
            s8 delta = (s8)heading - trail->angle;

            if (delta > 20)
                trail->angle += 20;
            else if (delta < 20)
                trail->angle -= 20;
            else
                trail->angle = heading;
            Polar(&velocity, trail->angle, trail->radius);
            trail->velocityX = velocity.x;
            trail->velocityZ = velocity.z;
        }
        trail->position.x += trail->velocityX;
        trail->position.z += trail->velocityZ;
        return;
    }
    trail->active = 0;
    trail->flags |= 1;
}
