#include "player/player.h"

void Player_SubtractLifeNonlethal(struct Player *p, s32 d)
{
    if (p->kind == 1) {
        if (p->life < d + 1)
            p->life = 1;
        else
            p->life -= d;
    }
}
