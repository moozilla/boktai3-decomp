#include "effects/projectiles/timed_sprite.h"
#include "engine/ram.h"

void Memory_Clear(void *, u32);

static inline u8 Tst(u32 *m, s32 i)
{
    if (*m & (1 << i))
        return TRUE;
    return FALSE;
}

struct TimedSprite *DirectionalProjectile_AllocateSlot(struct TimedSpritePool *pool)
{
    s32 i;
    struct TimedSprite *sprite;
    for (i = 0; i < 12; i++) {
        if (!Tst(&pool->allocated, i)) {
            sprite = &pool->sprites[i];
            pool->allocated |= 1 << i;
            Memory_Clear(sprite, sizeof(*sprite));
            sprite->slot = i;
            return sprite;
        }
    }
    return 0;
}
