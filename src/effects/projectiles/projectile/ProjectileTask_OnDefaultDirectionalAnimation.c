#include "effects/projectiles/projectile_task.h"

s32 ProjectileTask_OnDefaultDirectionalAnimation(struct Task4E01Projectile *projectile)
{
    if (projectile->frame == 3) {
        s32 facing = ((u16)projectile->params.direction + 0x70) >> 5;
        s32 mask = 7;
        struct ContactSwarmSprite *sprite = &projectile->sprite;
        facing &= mask;
        if (facing & 1)
            sprite->frame = 0x20;
        else if ((facing >> 1) & 1)
            sprite->frame = 0x21;
        else
            sprite->frame = 0x1f;
        if (facing <= 2)
            sprite->flags &= ~12;
        else if (facing <= 4)
            sprite->flags = (sprite->flags & ~4) | 8;
        else if (facing <= 5)
            sprite->flags |= 12;
        else
            sprite->flags = (sprite->flags | 4) & ~8;
    }
    if (projectile->frame > 5)
        return 2;
    return 0;
}
