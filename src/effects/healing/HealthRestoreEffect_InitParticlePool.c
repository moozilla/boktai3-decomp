#include "effects/healing/healing_effect.h"
#include "engine/engine.h"

void HealthRestoreEffect_InitParticlePool(struct HealthRestoreEffect *effect)
{
    const struct SpriteEffectTileResource *resource = AnimData_FindEntry(0x1C1E);
    s32 i;

    for (i = 0; i < 8; i++) {
        effect->particles[i].resource = resource;
        ParticleSprite_Initialize(&effect->particles[i].drawable, resource, 17);
        Effect_SetOrigin(&effect->particles[i].drawable, -4, -4);
        SpriteDrawable_SelectTileFrame(&effect->particles[i].drawable,
                                       effect->particles[i].resource, 2);
        Effect_SetPalette(&effect->particles[i].drawable, 1);
        effect->particles[i].drawable.priority = 0;
        effect->particles[i].age = 0;
        effect->particles[i].active = 0;
    }
}
