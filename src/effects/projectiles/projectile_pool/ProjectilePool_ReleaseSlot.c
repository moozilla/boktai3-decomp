#include "effects/projectiles/projectile_pool.h"

void Sprite_Remove(void *);

void ProjectilePool_ReleaseSlot(struct TimedProjectilePool *pool, struct ProjectileSlot *slot,
                                u32 index)
{
    slot->sprite.flags |= 1;
    Sprite_Remove(&slot->sprite.flags);
    pool->mask &= ~(1 << index);
}
