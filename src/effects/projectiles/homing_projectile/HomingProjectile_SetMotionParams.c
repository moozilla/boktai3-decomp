#include "effects/projectiles/homing_projectile.h"

void HomingProjectile_SetMotionParams(struct HomingParams *params, u16 delay, u32 speed, u8 angle,
                                      u8 variant)
{
    params->delay = delay;
    params->speed = speed;
    params->angle = angle;
    params->variant = variant;
}
