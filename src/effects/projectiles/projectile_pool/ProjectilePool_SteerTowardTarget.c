#include "effects/projectiles/projectile_pool.h"
// While within homing frames turns the slot angle by turnStep toward its target and marks it dirty; called by TimedSpriteEffect_UpdateDefault

s32 Math_Atan2(s32, s32);

void ProjectilePool_SteerTowardTarget(struct ProjectileSlot *slot)
{
    struct ProjectileConfig *config = &slot->params;
    struct ContactPosition *target;
    if (slot->timer < config->homingFrames && (target = slot->target) != NULL) {
        struct ContactPosition *position = &slot->sprite.position;
        u8 angle = Math_Atan2(target->x - position->x, target->z - position->z);
        s8 diff;
        u8 current = config->angle;
        s32 signedAngle = (s8)angle;
        diff = signedAngle - current;
        if (diff > config->turnStep)
            config->angle += config->turnStep;
        else if (diff < config->turnStep)
            config->angle -= config->turnStep;
        else
            config->angle = angle;
        {
            u32 one = 1;
            slot->flags |= one;
        }
    }
}
