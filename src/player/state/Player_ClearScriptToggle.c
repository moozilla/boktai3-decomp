#include "global.h"
#include "player/player.h"

void Player_ClearScriptToggle(void)
{
    struct Player *p = gPlayers[0];

    if (p != 0)
        p->resetState740 = 0;
}
