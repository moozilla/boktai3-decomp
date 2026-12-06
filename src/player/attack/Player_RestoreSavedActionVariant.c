#include "global.h"
#include "player/player.h"
// sets actionVariant to savedActionIndex+1 when positive else 0

void Player_RestoreSavedActionVariant(struct Player *p)
{
    if (p->statModifierContext.savedActionIndex > 0)
        p->actionVariant = p->statModifierContext.savedActionIndex + 1;
    else
        p->actionVariant = 0;
}
