#include "global.h"
#include "player/player.h"
// Drains the trance gauge of a controlled player outside a trance (clamped at zero).

void Player_DrainTranceCharge(struct Player *p, s32 amount)
{
    if (p->kind == 1 && p->actionMode == PLAYER_MODE_NORMAL) {
        if (p->tranceCharge <= amount)
            p->tranceCharge = 0;
        else
            p->tranceCharge -= amount;
    }
}
