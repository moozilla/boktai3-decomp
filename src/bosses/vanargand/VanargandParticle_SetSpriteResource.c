#include "bosses/vanargand/sprite_particles.h"

void VanargandParticle_SetSpriteResource(struct VanargandParticleParams *params, u32 resource,
                                         u32 frame, s32 paletteBank)
{
    params->resource = resource;
    params->frame = frame;
    params->paletteBank = paletteBank;
}
