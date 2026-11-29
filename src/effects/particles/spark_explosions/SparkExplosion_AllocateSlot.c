#include "effects/particles/burst_emitter.h"
static inline u8 SparkExplosion_IsOccupied(struct BurstEmitterPool *pool, s32 index)
{
    if (pool->used & (1 << index))
        return TRUE;
    return FALSE;
}

struct BurstEmitter *SparkExplosion_AllocateSlot(struct BurstEmitterPool *pool)
{
    s32 i;

    for (i = 0; i < 5; i++) {
        if (!SparkExplosion_IsOccupied(pool, i)) {
            struct BurstEmitter *emitter = &pool->slots[i];

            emitter->index = i;
            pool->used |= 1 << i;
            return emitter;
        }
    }
    return NULL;
}
