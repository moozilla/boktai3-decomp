#include "effects/projectiles/projectile_task.h"
void Projectile_UpdateSecondaryExpiry(void);

s32 Projectile_InitSecondaryExpiry(struct Task4E01Projectile *projectile)
{
    struct ContactSwarmSprite *sprite;
    Projectile_SetUpdateCallback(&projectile->params, Projectile_UpdateSecondaryExpiry);
    sprite = &projectile->sprite;
    sprite->frame = 0x19;
    return 0;
}
