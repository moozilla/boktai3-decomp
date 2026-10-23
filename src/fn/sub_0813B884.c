#include "global.h"

void Player_RecalculateDerivedStats(void *);
void Player_ClampStatsAndSyncStatus(void *);
void Player_RefreshBodyCollision(void *);
void PlayerAction_RefreshModifiers(void *);

void Player_RefreshStatsAndVitals(void *p)
{
    Player_RecalculateDerivedStats(p);
    Player_ClampStatsAndSyncStatus(p);
    Player_RefreshBodyCollision(p);
    PlayerAction_RefreshModifiers(p);
}
