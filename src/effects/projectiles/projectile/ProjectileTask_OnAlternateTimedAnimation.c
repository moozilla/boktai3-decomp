#include "effects/projectiles/projectile_task.h"
#include "engine/word_flags.h"

u32 ProjectileTask_OnAlternateTimedAnimation(struct Task4E01Projectile *projectile)
{
    WordFlags_Set(2, &projectile->flags);
    if (projectile->frame >= projectile->params.lifetime) {
        return 2;
    }
    return 0;
}
