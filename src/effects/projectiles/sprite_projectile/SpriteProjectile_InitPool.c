#include "effects/projectiles/sprite_projectile.h"
#include "engine/ram.h"

u32 SpriteProjectile_InitPool(struct ProjectilePool *pool)
{
    pool->allocated = 0;
    gPooledSpriteManager = pool;
    return 0;
}
