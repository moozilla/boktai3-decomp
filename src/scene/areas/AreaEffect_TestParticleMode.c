#include "global.h"
#include "scene/areas/area_effect.h"
s32 SunClock_GetPhase(void);
s32 AreaEffect_TestParticleMode(struct AreaEffectManager *manager)
{
    if (manager->unknown1C != 0 && (u32)(SunClock_GetPhase() - 1) > 2)
        return 1;
    return 0;
}
