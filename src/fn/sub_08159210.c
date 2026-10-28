#include "global.h"

extern u8 *gPlayers;
void Player_ApplyPeriodicStatChanges(u8 *);

void Player_RefreshLifeState(void)
{
    if (gPlayers != 0) {
        Player_ApplyPeriodicStatChanges(gPlayers);
    }
}
