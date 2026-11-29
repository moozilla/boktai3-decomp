#include "effects/projectiles/projectile_pool.h"
s32 ProjectilePool_Init(struct TimedProjectilePool *);
s32 ProjectilePool_Update(struct TimedProjectilePool *);
u32 ProjectilePool_Destroy(struct TimedProjectilePool *);

struct TimedProjectilePool *ProjectilePool_Create(void)
{
    struct TimedProjectilePool *pool = Task_Create(8, sizeof(struct TimedProjectilePool));
    if (pool) {
        Task_SetCallbacks(pool, (void (*)(void *))ProjectilePool_Update,
                          (void (*)(void *))ProjectilePool_Destroy);
        if (ProjectilePool_Init(pool) < 0) {
            Task_Kill(pool);
            return 0;
        }
    }
    return pool;
}
