#include "effects/projectiles/projectile_pool.h"

void sub_08202F48(struct ProjectileSlot *);

s32 TimedSpriteEffect_UpdateDefault(struct ProjectileSlot *slot, s32 index)
{
    {
        u32 mask = 2;
        slot->flags = slot->flags | mask;
    }
    sub_08202F48(slot);
    if (slot->timer > slot->params.duration)
        return 1;
    return 0;
}
