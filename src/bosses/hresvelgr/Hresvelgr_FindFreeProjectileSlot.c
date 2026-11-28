#include "global.h"
#include "bosses/hresvelgr/hresvelgr_projectile.h"

struct HresvelgrProjectile *Hresvelgr_FindFreeProjectileSlot(void)
{
    struct HresvelgrProjectilePool *pool = gHresvelgrProjectilePool;
    struct HresvelgrProjectile *projectile;
    s32 i;

    if (pool->count >= 16)
        return 0;
    projectile = pool->projectiles;
    for (i = 0; i < 16; projectile++, i++) {
        if (projectile->state == 0 && (projectile->sprite.flags & 1))
            return projectile;
    }
    return 0;
}
