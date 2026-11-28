#include "effects/projectiles/projectile_pool.h"
#include "engine/ram.h"
u32 ProjectilePool_Init(struct TimedProjectilePool *pool)
{
    struct ProjectileSlot *slot;
    s32 i;
    gProjectilePool = pool;
    pool->mask = 0;
    slot = pool->slots;
    for (i = 0; i < 16; i++, slot++)
        TimedSpriteEffect_InitSlot(pool, slot, i);
    return 0;
}
