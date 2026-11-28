#include "effects/projectiles/homing_projectile.h"
#include "engine/ram.h"

u32 HomingProjectile_GetActiveCount(void)
{
    return gHomingManager->count;
}
