#include "effects/projectiles/sprite_projectile.h"
#include "engine/ram.h"

void Sprite_Remove(void *);

static inline u8 Tst(u32 *m, s32 i)
{
    if (*m & (1 << i))
        return TRUE;
    return FALSE;
}

u32 SpriteProjectile_DestroyPool(struct ProjectilePool *pool)
{
    s32 i;
    for (i = 0; i < 10; i++) {
        if (Tst(&pool->allocated, i))
            Sprite_Remove(&pool->entries[i]);
    }
    gPooledSpriteManager = 0;
    return 0;
}
