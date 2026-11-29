#include "effects/projectiles/homing_projectile.h"
#include "engine/ram.h"

void Collider_Remove(void *);
void HomingProjectile_ReleaseSlot(struct HomingManager *, struct HomingSlot *, s32);

u32 HomingProjectile_DestroyManager(struct HomingManager *manager)
{
    struct HomingSlot *p = manager->slots;
    s32 i;
    for (i = 0; i < 3; i++, p++) {
        if (manager->activeMask & (1 << i)) {
            Collider_Remove(&p->primaryCollider);
            HomingProjectile_ReleaseSlot(manager, p, i);
        }
    }
    return (u32)(gHomingManager = 0);
}
