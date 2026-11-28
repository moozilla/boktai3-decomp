#include "global.h"
#include "player/player.h"

void Player_SubtractActionGauge(struct Player *p, s32 amount)
{
    if (p->statusValue <= amount)
        p->statusValue = 0;
    else
        p->statusValue -= amount;
}
