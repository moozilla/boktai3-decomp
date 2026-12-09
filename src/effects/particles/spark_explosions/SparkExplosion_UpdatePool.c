#include "effects/particles/burst_emitter.h"
static inline u8 SparkExplosion_IsOccupied(struct BurstEmitterPool *pool, s32 index)
{
    if (pool->used & (1 << index))
        return TRUE;
    return FALSE;
}
void SparkExplosion_StateIdle(struct BurstEmitterPool *, struct BurstEmitter *);
void (*const gSparkExplosionStateHandlers[])(struct BurstEmitterPool *, struct BurstEmitter *) = {
    SparkExplosion_StateIdle,
    SparkExplosion_TickActive,
    SparkExplosion_ReleaseSlot,
};

s32 SparkExplosion_UpdatePool(struct BurstEmitterPool *pool)
{
    s32 i;
    if (pool->used) {
        for (i = 0; i <= 4; i++) {
            if (SparkExplosion_IsOccupied(pool, i)) {
                struct BurstEmitter *emitter = &pool->slots[i];
                gSparkExplosionStateHandlers[emitter->state](pool, emitter);
            }
        }
    }
    return 0;
}
