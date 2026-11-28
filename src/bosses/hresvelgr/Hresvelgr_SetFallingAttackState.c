#include "global.h"
#include "bosses/hresvelgr/hresvelgr_projectile.h"

void Hresvelgr_SetFallingAttackState(struct HresvelgrProjectile *projectile,
                                     void (*state)(struct HresvelgrProjectile *))
{
    projectile->state = state;
    projectile->timer = 0;
    projectile->phase = 0;
}
