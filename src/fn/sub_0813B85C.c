#include "global.h"

void Player_InitializeStatsFromScript(void *);
void Player_RefreshBodyCollision(void *);

void Player_InitVitalsAndCollisionFromScript(void *p)
{
    Player_InitializeStatsFromScript(p);
    Player_RefreshBodyCollision(p);
}
