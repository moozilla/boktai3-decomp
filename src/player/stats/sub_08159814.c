#include "global.h"
#include "player/player.h"

void sub_08159814(struct Player *p, s32 amount)
{
    if (p->kind == 1 && p->actionMode == 0) {
        if (p->statHundredths <= amount)
            p->statHundredths = 0;
        else
            p->statHundredths -= amount;
    }
}
