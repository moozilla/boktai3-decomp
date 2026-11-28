#include "global.h"
#include "player/player.h"

void Player_IncrementActionSpeedBonus(struct Player *p, s32 value)
{
    if (value == 0)
        p->movementSpeedReduction++;
}
