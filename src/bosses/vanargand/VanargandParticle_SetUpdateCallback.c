#include "bosses/vanargand/sprite_particles.h"

void VanargandParticle_SetUpdateCallback(struct VanargandParticleParams *params,
                                         u32 (*update)(struct VanargandParticle *, s32))
{
    params->update = update;
}
