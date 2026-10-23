#include "global.h"

void Player_ClampStatsAndSyncStatus(void *);
void Player_RefreshBodyCollision(void *);

void Player_RefreshVitalsAndCollision(void *p)
{
    Player_ClampStatsAndSyncStatus(p);
    Player_RefreshBodyCollision(p);
}
