#include "global.h"
#include "player/player.h"
#include "scene/areas/area_effect_link.h"
// Returns the link session per-player value for the player's slot or 0 (out-of-line form of the static inline LinkPlayer_GetSlotValue)

u8 LinkPlayer_ReadSlotValue(struct Player *p)
{
    s32 slot = p->slot;

    if (gLinkSession == NULL || slot < 0)
        return 0;
    return gLinkSession->playerValues[slot];
}
