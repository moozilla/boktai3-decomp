#include "effects/projectiles/timed_sprite.h"
#include "engine/ram.h"

s32 DirectionalProjectile_InitPool(struct TimedSpritePool *);
s32 TimedSpritePool_UpdateActive(struct TimedSpritePool *);
u32 DirectionalProjectile_DestroyPool(struct TimedSpritePool *);

struct TimedSpritePool *DirectionalProjectile_EnsurePool(void)
{
    struct TimedSpritePool *pool;
    if (gMovingSpritePool != 0)
        return (struct TimedSpritePool *)gMovingSpritePool;
    pool = Task_Create(0xa, sizeof(struct TimedSpritePool));
    if (pool != 0) {
        Task_SetCallbacks(pool, (void (*)(void *))TimedSpritePool_UpdateActive,
                          (void (*)(void *))DirectionalProjectile_DestroyPool);
        if (DirectionalProjectile_InitPool(pool) < 0) {
            Task_Kill(pool);
            return 0;
        }
    }
    return pool;
}
