#include "global.h"
#include "scene/areas/area_effect.h"

s32 Div(s32, s32);

s32 AreaEffect_ScaleResourceGain(s32 amount)
{
    s32 result = Div(amount * gGameState->sunLevel, 10);
    if (result <= 0)
        result = 1;
    return result;
}
