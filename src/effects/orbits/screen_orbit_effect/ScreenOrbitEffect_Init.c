#include "global.h"
#include "engine/engine.h"
#include "effects/orbits/screen_orbit_effect.h"
#include "engine/ram.h"

s32 ScreenOrbitEffect_Init(struct ScreenOrbitEffect *effect)
{
    s32 i;

    gEffectQuad = (u32)effect;
    effect->resource = AnimData_FindEntry(0x1C1A);
    effect->center.x = 120;
    effect->center.y = 80;
    effect->center.z = 0;
    for (i = 0; i < 4; i++)
        ScreenOrbitEffect_InitSlot(effect, &effect->slots[i]);
    return 0;
}
