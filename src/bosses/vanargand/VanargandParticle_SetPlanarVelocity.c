#include "bosses/vanargand/sprite_particles.h"

void VanargandParticle_SetPlanarVelocity(struct VanargandParticleParams *params, s32 velocityX,
                                         s32 velocityY)
{
    params->velocityX = velocityX;
    params->velocityY = velocityY;
    params->velocityZ = 0;
}
