#include "effects/projectiles/timed_sprite.h"
#include "engine/ram.h"

extern void *gTimedSpriteStateHandlers[];
s32 sub_08249240(void *, void *, void *);

static inline u8 IsActive(u32 *mask, s32 slot)
{
    if (*mask & (1 << slot))
        return TRUE;
    return FALSE;
}

s32 TimedSpritePool_UpdateActive(struct TimedSpritePool *pool)
{
    s32 i;
    for (i = 0; i < 12; i++) {
        if (IsActive(&pool->allocated, i))
            sub_08249240(pool, &pool->sprites[i], gTimedSpriteStateHandlers[pool->sprites[i].state]);
    }
    return 0;
}
