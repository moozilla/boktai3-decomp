#include "global.h"
#include "player/player.h"

void Player_EnableShadow(void)
{
    struct Player *p = gPlayers[0];

    if (p != 0)
        p->shadowEnabled = 1;
}
