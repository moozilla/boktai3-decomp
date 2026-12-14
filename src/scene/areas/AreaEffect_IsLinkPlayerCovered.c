#include "engine/word_flags.h"
#include "global.h"
#include "system/game_state/game_state.h"
#include "scene/areas/area_effect.h"
#include "scene/areas/area_effect_link.h"
s32 AreaEffect_FindContainingEntry(struct ContactPosition *);
static inline u8 AreaEffect_GetLinkedPlayerValue(const struct AreaEffectLinkState *link, s32 i)
{
    if (link == 0 || i < 0)
        return 0;
    return link->playerValues[i];
}
s32 AreaEffect_IsLinkPlayerCovered(struct Player *player)
{
    s32 i = player->slot;
    if (AreaEffect_GetLinkedPlayerValue(gLinkSession, i) == 0)
        return 0;
    if (WordFlags_Has(2, &gGameState->flags868))
        return 1;
    if (gAreaEffectManager == 0)
        return 0;
    if (AreaEffect_FindContainingEntry(&player->body.position) >= 0)
        return 1;
    return 0;
}
