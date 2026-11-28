#include "engine/word_flags.h"
#include "global.h"
#include "system/game_state/game_state.h"
#include "scene/areas/area_effect.h"
s32 AreaEffect_FindContainingEntry(struct SceneVec *);
s32 AreaEffect_ScaleResourceGain(s32);
s32 AreaEffect_ScaleGainAtPosition(struct SceneVec *position, s32 amount)
{
    if (gGameState->unk876 == 0)
        goto no;
    if (WordFlags_Has(2, &gGameState->flags868))
        goto yes;
    if (AreaEffect_FindContainingEntry(position) >= 0)
        goto yes;
    if (gAreaEffectManager->override != 0)
        goto yes;
no:
    return 0;
yes:
    return AreaEffect_ScaleResourceGain(amount);
}
