#include "effects/projectiles/homing_projectile.h"

struct HomingSlot *HomingProjectile_FindFreeSlot(struct HomingManager *manager, s32 *out)
{
    struct HomingSlot *p = manager->slots;
    s32 i;
    for (i = 0; i < 3; i++, p++) {
        if (!(manager->activeMask & (1 << i))) {
            *out = i;
            return p;
        }
    }
    return 0;
}
