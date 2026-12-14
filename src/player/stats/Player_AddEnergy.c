#include "player/player.h"

void Player_AddEnergy(struct Player *p, u32 d)
{
    if (p->kind == PLAYER_KIND_CONTROLLED) {
        p->energy += d;
        if (p->energy >= p->maxEnergy)
            p->energy = p->maxEnergy;
    }
}
