#include "bosses/vanargand/sprite_particles.h"

void VanargandParticle_SetMotionParams(struct VanargandParticleParams *params, u32 flags,
                                       u32 lifetime, u32 direction, u32 speed)
{
    params->flags = flags;
    params->lifetime = lifetime;
    params->direction = direction;
    params->speed = speed;
}
