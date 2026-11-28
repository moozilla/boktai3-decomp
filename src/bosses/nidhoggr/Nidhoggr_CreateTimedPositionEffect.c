#include "bosses/nidhoggr/nidhoggr_animation.h"

void ExplosionEffect_Create(u32, u32, u32, u32, u32);

void Nidhoggr_CreateTimedPositionEffect(u32 position, struct Nidhoggr *boss)
{
    ExplosionEffect_Create(position, 0x10, boss->attackPower, 0xa, 0);
}
