#include "global.h"
#include "player/player.h"

void Player_AddResistance(struct Player *p, s32 i, s32 add)
{
    s32 value;

    if (p != 0) {
        value = p->cueDefenses[i] + add;
        if (value > 9)
            value = 10;
        p->cueDefenses[i] = value;
    }
}
