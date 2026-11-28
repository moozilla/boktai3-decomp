#include "bosses/vanargand/sprite_particles.h"

void VanargandParticle_SetAnimationTrack(struct VanargandParticleParams *params, u32 script,
                                         u16 sequence)
{
    params->script = script;
    params->sequence = sequence;
}
