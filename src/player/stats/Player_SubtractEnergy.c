#include "player/player.h"

void Player_SubtractEnergy(struct Player *p, s32 d)
{
    if (p->kind == PLAYER_KIND_CONTROLLED) {
        if (p->energy < d)
            p->energy = 0;
        else
            p->energy -= d;
    }
}
