#include "effects/projectiles/projectile_task.h"

void TimedEffect_UpdateDeceleration(void);

s32 Projectile_InitArcFlight(struct Task4E01Projectile *projectile)
{
    struct ContactSwarmSprite *sprite;
    Projectile_SetUpdateCallback(&projectile->params, TimedEffect_UpdateDeceleration);
    sprite = &projectile->sprite;
    sprite->frame = 25;
    {
        u32 mask = ~1;
        projectile->flags = mask & projectile->flags;
    }
    projectile->runtime.arcStartHeight = projectile->sprite.position.y;
    return 0;
}
