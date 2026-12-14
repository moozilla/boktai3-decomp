#include "engine/word_flags.h"
#include "global.h"
#include "system/game_state/game_state.h"
#include "scene/areas/area_effect_link.h"
s32 AreaEffect_FindContainingEntry(struct ContactPosition *);
s32 AreaEffect_ScaleLinkResourceGain(s32);
static inline u16 AreaEffect_GetLinkResourceValue(const struct AreaEffectLinkState *link)
{
    if (link == 0)
        return 0;
    return link->value;
}
s32 AreaEffect_ScaleLinkGainAtPosition(struct ContactPosition *position, s32 gain)
{
    if (AreaEffect_GetLinkResourceValue(gLinkSession) == 0)
        return 0;
    if (!WordFlags_Has(2, &gGameState->flags868) && AreaEffect_FindContainingEntry(position) < 0)
        return 0;
    return AreaEffect_ScaleLinkResourceGain(gain);
}
