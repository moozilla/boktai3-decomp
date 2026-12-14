#include "engine/word_flags.h"
#include "global.h"
#include "system/game_state/game_state.h"
#include "scene/areas/area_effect.h"
s32 AreaEffect_FindContainingEntry(struct ContactPosition *);
s32 AreaEffect_ScaleResourceGain(s32);
s32 AreaEffect_ScaleGainAtPosition(struct ContactPosition *position, s32 amount)
{
    if (gGameState->sunLevel == 0)
        return 0;
    if (!WordFlags_Has(2, &gGameState->flags868) && AreaEffect_FindContainingEntry(position) < 0 &&
        gAreaEffectManager->override == 0)
        return 0;
    return AreaEffect_ScaleResourceGain(amount);
}
