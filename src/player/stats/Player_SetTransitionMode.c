#include "global.h"
#include "player/player.h"

void Player_SetTransitionMode(s32 mode)
{
    struct Player *p = gPlayers[0];

    if (p != 0)
        p->actionVariant = mode;
}
