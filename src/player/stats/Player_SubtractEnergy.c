#include "player/player.h"

void Player_SubtractEnergy(struct Player *p, s32 d)
{
    if (p->kind == 1) {
        if (p->energy < d)
            p->energy = 0;
        else
            p->energy -= d;
    }
}
