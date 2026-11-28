#include "global.h"
#include "bosses/hresvelgr/hresvelgr_projectile.h"

struct ContactPosition *TetherActor_GetPosition(void);
s32 Math_Atan2(s32, s32);
void TetherActor_RequestKindNineAction(s32, s32);

void Hresvelgr_RepelNearbyTetherActor(struct HresvelgrProjectile *projectile)
{
    struct ContactPosition *target = TetherActor_GetPosition();
    s32 dx = target->x - projectile->sprite.position.x;
    s32 dz = target->z - projectile->sprite.position.z;

    if (dx * dx + dz * dz < 0x10000)
        TetherActor_RequestKindNineAction(0x80, Math_Atan2(dx, dz));
}
