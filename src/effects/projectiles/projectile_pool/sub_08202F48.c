#include "effects/projectiles/projectile_pool.h"

s32 Math_Atan2(s32, s32);

void sub_08202F48(struct ProjectileSlot *slot)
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
