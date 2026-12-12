#include "global.h"
#include "player/player.h"
#include "system/game_state/game_state.h"

s32 Player_IsStatBBelow(struct Player *p, s32 threshold)
{
    s32 value;
    if (!p->statModifierContext.statBOverrideEnabled)
        value = p->energy;
    else if (p->statModifierContext.statBOverrideMode == 7)
        value = gGameState->carriedSoll;
    else
        value = p->energy;
    if (value < threshold)
        return 1;
    return 0;
}
