#include "bosses/nidhoggr/nidhoggr_animation.h"

void ExplosionEffect_Create(struct ContactPosition *, s32, u32, u32, u32);

void Nidhoggr_CreateTimedPositionEffect(struct ContactPosition *position, struct Nidhoggr *boss)
{
    ExplosionEffect_Create(position, 0x10, boss->attackPower, 0xa, 0);
}
