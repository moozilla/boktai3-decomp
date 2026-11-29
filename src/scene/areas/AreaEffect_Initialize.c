#include "global.h"
#include "scene/areas/area_effect.h"

s32 AreaEffect_GetInitialParticleMode(void);

s32 AreaEffect_Initialize(struct AreaEffectManager *manager)
{
    manager->unknown1C = AreaEffect_GetInitialParticleMode();
    manager->count = 0;
    manager->graphicsId = 0x1C7;
    manager->visible = 0;
    gAreaEffectManager = manager;
    return 0;
}
