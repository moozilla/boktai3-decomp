#include "global.h"
#include "player/player.h"

void sub_0814A4F8(struct Player *p)
{
    if (p->statModifierContext.savedActionIndex > 0)
        p->actionVariant = p->statModifierContext.savedActionIndex + 1;
    else
        p->actionVariant = 0;
}
