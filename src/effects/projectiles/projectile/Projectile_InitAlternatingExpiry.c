#include "effects/projectiles/projectile_task.h"
void TimedEffect_TestDuration(void);

s32 Projectile_InitAlternatingExpiry(struct Task4E01Projectile *projectile)
{
    struct ContactSwarmSprite *sprite;
    Projectile_SetUpdateCallback(&projectile->params, TimedEffect_TestDuration);
    sprite = &projectile->sprite;
    sprite->frame = 0x19;
    return 0;
}
