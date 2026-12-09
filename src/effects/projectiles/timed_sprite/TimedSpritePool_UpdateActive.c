#include "effects/projectiles/timed_sprite.h"
#include "engine/ram.h"

void DirectionalProjectile_NoOpState(void);
void TimedSprite_UpdateBallisticFlight(void *, struct TimedSprite *);
void TimedSprite_UpdateBlinkAnimation(struct TimedSpritePool *, struct TimedSprite *);
static void *const sTimedSpriteStateHandlers[] = {
    DirectionalProjectile_NoOpState,
    TimedSprite_UpdateBallisticFlight,
    TimedSprite_UpdateBlinkAnimation,
};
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
            sub_08249240(pool, &pool->sprites[i],
                         sTimedSpriteStateHandlers[pool->sprites[i].state]);
    }
    return 0;
}
