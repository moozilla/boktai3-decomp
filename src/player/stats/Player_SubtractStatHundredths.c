#include "global.h"
#include "player/player.h"
// for kind 1 players in action mode 0 subtracts amount from statHundredths clamped at zero

void Player_SubtractStatHundredths(struct Player *p, s32 amount)
{
    if (p->kind == 1 && p->actionMode == 0) {
        if (p->statHundredths <= amount)
            p->statHundredths = 0;
        else
            p->statHundredths -= amount;
    }
}
