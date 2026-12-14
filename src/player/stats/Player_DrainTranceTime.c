#include "global.h"
#include "player/player.h"

void Player_DrainTranceTime(struct Player *p, s32 amount)
{
    if (p->tranceTime <= amount)
        p->tranceTime = 0;
    else
        p->tranceTime -= amount;
}
