#include "global.h"
#include "player/player.h"
#include "link/session/link_session_state.h"

s32 LinkPlayer_GetSelectedAbilityCost(struct Player *);

void Player_ConsumeActionResource(struct Player *p)
{
    s32 cost = LinkPlayer_GetSelectedAbilityCost(p);

    if (p->energy < cost) {
        if (gLinkSession)
            gLinkSession->energyConsumed += p->energy;
        p->energy = 0;
    } else {
        if (gLinkSession)
            gLinkSession->energyConsumed += cost;
        p->energy -= cost;
    }
}
