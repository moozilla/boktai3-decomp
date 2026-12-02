#include "global.h"
#include "player/player.h"
#include "link/session/link_session_state.h"

const struct LinkPlayerConfiguration *LinkPlayer_GetSessionPlayerData(struct Player *p)
{
    s32 slot = p->slot;
    const struct AreaEffectLinkState *session = gLinkSession;

    if (session == NULL || session->unavailable || slot < 0)
        return NULL;
    return &session->configuration.players[slot];
}
