#include "effects/projectiles/projectile_task.h"
void ProjectileTask_OnAlternateTimedAnimation(void);

s32 ProjectileTask_StartAlternateTimedAnimation(struct Task4E01Projectile *projectile)
{
    struct ContactSwarmSprite *sprite;
    Projectile_SetUpdateCallback(&projectile->params, ProjectileTask_OnAlternateTimedAnimation);
    sprite = &projectile->sprite;
    sprite->frame = 0x19;
    return 0;
}
