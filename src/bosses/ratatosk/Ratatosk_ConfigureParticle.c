#include "global.h"
#include "bosses/ratatosk/particle_config_layout.h"

void Ratatosk_ConfigureParticle(struct ParticleConfig *config, u16 duration, u32 mode, u8 angle,
                                u32 kind, u32 scale)
{
    config->duration = duration;
    config->mode = mode;
    config->angle = angle;
    config->kind = kind;
    config->scale = scale;
}
