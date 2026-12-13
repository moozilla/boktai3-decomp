#include "global.h"
#include "player/player.h"
#include "system/game_state/game_state.h"

void Player_SubtractStatB(struct Player *p, s32 amount)
{
    s32 value;
    if (!p->statModifierContext.statBOverrideEnabled)
        value = p->energy;
    else if (p->statModifierContext.statBOverrideMode == 7)
        value = gGameState->carriedSoll;
    else
        value = p->energy;
    if (value < amount)
        value = 0;
    else
        value -= amount;

    if (!p->statModifierContext.statBOverrideEnabled)
        p->energy = value;
    else if (p->statModifierContext.statBOverrideMode == 7)
        gGameState->carriedSoll = value;
    else
        p->energy = value;
}
