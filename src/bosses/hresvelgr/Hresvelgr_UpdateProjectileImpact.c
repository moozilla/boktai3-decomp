#include "global.h"
#include "bosses/hresvelgr/hresvelgr_projectile.h"

void Camera_RequestShake(s32);
void Hresvelgr_ReleaseProjectile(struct HresvelgrProjectile *);

void Hresvelgr_UpdateProjectileImpact(struct HresvelgrProjectile *projectile)
{
    s32 strength = 8 - projectile->timer;

    Camera_RequestShake(strength * strength);
    if (projectile->timer > 7)
        Hresvelgr_ReleaseProjectile(projectile);
    projectile->timer++;
}
