#include "global.h"
#include "player/player.h"

void Player_SubtractResistance(struct Player *p, s32 i, s32 d)
{
    if (p != 0) {
        if (p->cueDefenses[i] <= d)
            p->cueDefenses[i] = 0;
        else
            p->cueDefenses[i] -= d;
    }
}
