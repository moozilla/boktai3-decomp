#include "effects/projectiles/sprite_projectile.h"
#include "engine/ram.h"

u8 Sprite_BlinkUntilExpired(void *, u32, s32, s32);
void Sprite_Remove(void *);

void PooledSprite_UpdateRemoval(void *unused, struct Projectile *projectile)
{
    if (projectile->enter) {
        projectile->enter = 0;
        projectile->timer = 0;
    }
    if (Sprite_BlinkUntilExpired(projectile, projectile->timer, 60, 40)) {
        struct ProjectilePool *pool = gPooledSpriteManager;
        s32 slot = projectile->slot;
        pool->allocated &= ~(1 << slot);
        projectile->active = 0;
        Sprite_Remove(projectile);
        projectile->slot = -1;
        projectile->state = 0;
        projectile->lifetime = 0;
    } else
        projectile->timer++;
}
