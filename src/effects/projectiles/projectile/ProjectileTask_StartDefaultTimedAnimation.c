#include "effects/projectiles/projectile_task.h"
void ProjectileTask_OnDefaultTimedAnimation(void);

s32 ProjectileTask_StartDefaultTimedAnimation(struct Task4E01Projectile *projectile)
{
    struct ContactSwarmSprite *sprite;
    Projectile_SetUpdateCallback(&projectile->params, ProjectileTask_OnDefaultTimedAnimation);
    sprite = &projectile->sprite;
    sprite->frame = 0x19;
    return 0;
}
