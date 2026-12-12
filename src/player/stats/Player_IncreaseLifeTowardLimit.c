#include "player/player.h"

void Player_IncreaseLifeTowardLimit(struct Player *p, u32 d)
{
    if (p->kind == 1) {
        p->life += d;
        if (p->life >= p->maxLife)
            p->life = p->maxLife;
    }
}
