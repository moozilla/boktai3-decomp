#include "global.h"
#include "bosses/hresvelgr/hresvelgr_projectile.h"

void ScaledShadow_Destroy(struct ScaledShadow *);
void Hresvelgr_SetFallingAttackState(struct HresvelgrProjectile *, void *);

void Hresvelgr_ReleaseProjectile(struct HresvelgrProjectile *projectile)
{
    struct HresvelgrProjectilePool *pool = gHresvelgrProjectilePool;

    pool->count--;
    projectile->parameter = 0;
    projectile->sprite.flags |= 1;
    ScaledShadow_Destroy(&projectile->shadow);
    Hresvelgr_SetFallingAttackState(projectile, 0);
}
