#include "global.h"
#include "objects/sun_orb/sun_orb_effect.h"

s32 Math_Atan2(s32, s32);

/* Turns the orb's heading toward its target, or a quarter turn past it once close. */
void OrbitEffect_AdjustHeading(struct OrbitEffect *effect)
{
    struct OrbitEffectParams *params = &effect->params;

    if (params->targetSource) {
        struct OrbitEffectPosition *position = &effect->sprite.position;
        s8 desired = Math_Atan2(params->targetSource->x - position->x,
                                params->targetSource->z - position->z);
        s32 x = effect->params.targetSource->x - position->x;
        s32 z = effect->params.targetSource->z - position->z;

        if (x * x + z * z <= 0x3FFFF) {
            params->angle = desired + 64;
        } else {
            u8 current = params->angle;
            s32 heading = desired;
            s8 delta = heading - current;

            if (delta > params->unk_0C)
                params->angle = current + params->unk_0C;
            else if (delta < params->unk_0C)
                params->angle = current - params->unk_0C;
            else
                params->angle = desired;
        }
    }
    {
        u32 flag = 1;

        effect->flags |= flag;
    }
}
