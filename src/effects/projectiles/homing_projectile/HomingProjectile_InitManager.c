#include "effects/projectiles/homing_projectile.h"
#include "engine/ram.h"

void HomingProjectile_InitializeSlot(struct HomingManager *, struct HomingSlot *, s32);

u32 HomingProjectile_InitManager(struct HomingManager *manager)
{
    struct HomingSlot *p;
    s32 i;
    gHomingManager = manager;
    manager->activeMask = 0;
    p = manager->slots;
    for (i = 0; i < 3; i++, p++)
        HomingProjectile_InitializeSlot(manager, p, i);
    for (i = 0; i < 16; i++)
        manager->palettes[0][i] = 0;
    for (i = 0; i < 16; i++)
        manager->palettes[1][i] = 0x7FFF;
    return 0;
}
