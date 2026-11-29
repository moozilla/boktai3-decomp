#include "bosses/vanargand/sprite_particles.h"

void Memory_Clear(void *, u32);
void VanargandParticle_SetMotionParams(struct VanargandParticleParams *, u32, u32, u32, u32);
void VanargandParticle_SetSpriteResource(struct VanargandParticleParams *, u32, u32, s32);
void VanargandParticle_SetUpdateCallback(struct VanargandParticleParams *,
                                         u32 (*)(struct VanargandParticle *, s32));
u32 VanargandParticle_OnDefaultUpdate(struct VanargandParticle *, s32);

void VanargandParticle_InitParams(struct VanargandParticleParams *params)
{
    Memory_Clear(params, sizeof(*params));
    VanargandParticle_SetMotionParams(params, 0, 120, 0, 5);
    VanargandParticle_SetSpriteResource(params, 0x848F, 0, -1);
    VanargandParticle_SetUpdateCallback(params, VanargandParticle_OnDefaultUpdate);
    params->script = 0;
    params->sequence = 0;
}
