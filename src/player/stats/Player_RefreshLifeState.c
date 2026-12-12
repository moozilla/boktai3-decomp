#include "player/defeat_rewards.h"
#include "global.h"
#include "player/player.h"

void Player_ApplyPeriodicStatChanges(struct Player *);

/* Defeat handlers pass the last hit's attributes and the second X
 * argument from the spawn script. This build refreshes the first
 * player regardless of either value. */
void Player_RefreshLifeState(u32 hitAttributes, s32 rewardParameter)
{
    if (gPlayers[0] != 0)
        Player_ApplyPeriodicStatChanges(gPlayers[0]);
}
