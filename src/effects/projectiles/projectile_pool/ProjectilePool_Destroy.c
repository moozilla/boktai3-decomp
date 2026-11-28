#include "effects/projectiles/projectile_pool.h"
#include "engine/ram.h"
u32 ProjectilePool_Destroy(struct TimedProjectilePool *pool)
{
    struct ProjectileSlot *slot = pool->slots;
    s32 i;
    for (i = 0; i < 16; i++, slot++) {
        if (pool->mask & (1 << i))
            ProjectilePool_ReleaseSlot(pool, slot, i);
    }
    gProjectilePool = 0;
    return 0;
}
