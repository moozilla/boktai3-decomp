#include "global.h"
#include "effects/orbits/screen_orbit_effect.h"
#include "engine/ram.h"

u32 ScreenOrbitEffect_Destroy(struct ScreenOrbitEffect *effect)
{
    s32 i;

    for (i = 0; i < 4; i++)
        ScreenOrbitEffect_DestroySlot(effect, &effect->slots[i]);
    gEffectQuad = 0;
    return 0;
}
