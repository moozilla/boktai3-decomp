#include "global.h"
#include "player/player.h"

void Player_DisableShadow(void)
{
    struct Player *p = gPlayers[0];

    if (p != 0)
        p->shadowEnabled = 0;
}
