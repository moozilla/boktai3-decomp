#include "global.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "effects/orbits/transient_sprite_pool.h"

s32 TemporarySpritePool_Update(struct TemporarySpritePool *);
u32 TransientSpritePool_Destroy(struct TemporarySpritePool *);
s32 TransientSpritePool_Init(struct TemporarySpritePool *);

struct TemporarySpritePool *SpritePool_CreateSingleton(void)
{
    struct TemporarySpritePool *pool = (struct TemporarySpritePool *)gTransientSpritePool;

    if (!pool) {
        pool = (void *)Task_Create(10, sizeof(*pool));
        if (pool) {
            Task_SetCallbacks(&pool->task, TemporarySpritePool_Update, TransientSpritePool_Destroy);
            if (TransientSpritePool_Init(pool) < 0) {
                Task_Kill(&pool->task);
                return NULL;
            }
        }
    }
    return pool;
}
