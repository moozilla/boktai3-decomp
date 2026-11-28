#include "global.h"
#include "bosses/hresvelgr/hresvelgr_projectile.h"

void Anim_Remove(void *);
void ScaledShadow_Destroy(struct ScaledShadow *);

void Hresvelgr_DestroyProjectilePool(struct HresvelgrProjectilePool *pool)
{
    s32 i;
    struct HresvelgrProjectile *projectile = pool->projectiles;

    for (i = 0; i < 16; projectile++, i++) {
        if (projectile->sprite.active)
            Anim_Remove(&projectile->sprite);
        if (projectile->shadow.active)
            ScaledShadow_Destroy(&projectile->shadow);
    }
    gHresvelgrProjectilePool = 0;
}
