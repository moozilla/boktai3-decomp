#include "global.h"
#include "player/player.h"

void Player_ApplyPeriodicStatChanges(struct Player *);

void Player_RefreshLifeState(void)
{
    if (gPlayers[0] != 0)
        Player_ApplyPeriodicStatChanges(gPlayers[0]);
}
