#include "player/player.h"

void Player_SubtractLifeNonlethal(struct Player *p, s32 d)
{
    if (p->kind == PLAYER_KIND_CONTROLLED) {
        if (p->life < d + 1)
            p->life = 1;
        else
            p->life -= d;
    }
}
