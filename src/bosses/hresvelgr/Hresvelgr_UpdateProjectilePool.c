#include "global.h"
#include "bosses/hresvelgr/hresvelgr_projectile.h"

void Hresvelgr_UpdateProjectilePool(struct HresvelgrProjectilePool *pool)
{
    s32 i;
    struct HresvelgrProjectile *projectile = pool->projectiles;

    for (i = 0; i < 16; projectile++, i++) {
        if (projectile->state != 0)
            projectile->state(projectile);
    }
}
