#include "effects/projectiles/projectile_pool.h"

void ProjectilePool_SteerTowardTarget(struct ProjectileSlot *);

s32 TimedSpriteEffect_UpdateDefault(struct ProjectileSlot *slot, s32 index)
{
    {
        u32 mask = 2;
        slot->flags = slot->flags | mask;
    }
    ProjectilePool_SteerTowardTarget(slot);
    if (slot->timer > slot->params.duration)
        return 1;
    return 0;
}
