#include "effects/projectiles/projectile_task.h"
void Projectile_UpdateTimedRemoval(void);

s32 ProjectileTask_StartType4TimedAnimation(struct Task4E01Projectile *projectile)
{
    struct ContactSwarmSprite *sprite;
    Projectile_SetUpdateCallback(&projectile->params, Projectile_UpdateTimedRemoval);
    sprite = &projectile->sprite;
    sprite->frame = 0x19;
    return 0;
}
