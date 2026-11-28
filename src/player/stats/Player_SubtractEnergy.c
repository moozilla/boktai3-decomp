#include "player/player.h"

void Player_SubtractEnergy(struct Player *p, s32 d)
{
    if (p->kind == 1) {
        if (p->currentStatB < d)
            p->currentStatB = 0;
        else
            p->currentStatB -= d;
    }
}
