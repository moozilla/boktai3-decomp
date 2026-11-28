#include "bosses/vanargand/sprite_particles.h"
#include "scene/terrain/terrain_overlay.h"

void VanargandParticle_InitParams(struct VanargandParticleParams *);
void Sprite_InitUnlinked(void *, void *, s32);

static inline void ClearEntryFields(void *destination)
{
    u32 zero = 0;
    CpuSet(&zero, destination, 0x05000002);
}

void SpritePool_InitEntry(struct VanargandParticlePool *pool, struct VanargandParticle *particle,
                          s32 index)
{
    struct VanargandParticleParams *params = &particle->params;
    VanargandParticle_InitParams(params);
    particle->timer = 0;
    ClearEntryFields(&particle->heading);
    AnimData_Load(&particle->resource, params->resource);
    Sprite_InitUnlinked(&particle->sprite, &particle->resource, 0x11);
}
