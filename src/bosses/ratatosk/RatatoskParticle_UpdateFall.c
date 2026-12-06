#include "global.h"
#include "bosses/ratatosk/ratatosk_small_particle.h"
// Accelerates fall speed by the config scale; adds it to fall distance and marks the motion dirty

s32 RatatoskParticle_UpdateFall(struct Particle *e)
{
    u32 bit;
    e->fallSpeed += e->config.scale;
    e->fallDistance += e->fallSpeed;
    bit = 1;
    e->motionFlags |= bit;
    return 0;
}
