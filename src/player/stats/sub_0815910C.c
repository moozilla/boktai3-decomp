#include "global.h"
#include "engine/ram.h"
#include "system/game_state/game_state.h"
s32 sub_0815910C(u8 *item)
{
    s32 bonus;
    if (gGameState->form == 6)
        return gPlayerLinkAttackBonus;
    bonus = 0;
    if (item == NULL)
        return (bonus + gGameState->level) >> 1;
    if (item[1] == 0x55)
        bonus = item[2];
    if (bonus > 120)
        bonus = 120;
    bonus = (bonus + gGameState->level) >> 1;
    return bonus;
}
