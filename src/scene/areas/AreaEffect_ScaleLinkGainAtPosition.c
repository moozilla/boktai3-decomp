#include "engine/word_flags.h"
#include "global.h"
#include "system/game_state/game_state.h"
#include "scene/areas/area_effect_link.h"
s32 AreaEffect_FindContainingEntry(struct SceneVec *);
s32 AreaEffect_ScaleLinkResourceGain(s32);
static inline u16 AreaEffect_GetLinkResourceValue(const struct AreaEffectLinkState *link)
{
    if (link == 0)
        return 0;
    return link->value;
}
s32 AreaEffect_ScaleLinkGainAtPosition(struct SceneVec *position, s32 gain)
{
    if (AreaEffect_GetLinkResourceValue(gLinkSession) == 0)
        goto no;
    if (WordFlags_Has(2, &gGameState->flags868))
        goto yes;
    if (AreaEffect_FindContainingEntry(position) >= 0)
        goto yes;
no:
    return 0;
yes:
    return AreaEffect_ScaleLinkResourceGain(gain);
}
