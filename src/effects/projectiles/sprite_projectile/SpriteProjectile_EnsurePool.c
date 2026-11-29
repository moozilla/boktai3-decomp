#include "effects/projectiles/sprite_projectile.h"
#include "engine/ram.h"

s32 SpriteProjectile_InitPool(struct ProjectilePool *);
s32 StateSlotPool_Update(struct ProjectilePool *);
u32 SpriteProjectile_DestroyPool(struct ProjectilePool *);

struct ProjectilePool *SpriteProjectile_EnsurePool(void)
{
    struct ProjectilePool *pool;
    if (gPooledSpriteManager != 0)
        return gPooledSpriteManager;
    pool = Task_Create(0x8, sizeof(struct ProjectilePool));
    if (pool != 0) {
        Task_SetCallbacks(pool, (void (*)(void *))StateSlotPool_Update,
                          (void (*)(void *))SpriteProjectile_DestroyPool);
        if (SpriteProjectile_InitPool(pool) < 0) {
            Task_Kill(pool);
            return 0;
        }
    }
    return pool;
}
