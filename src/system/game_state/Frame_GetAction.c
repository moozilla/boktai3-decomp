#include "global.h"
#include "system/game_state/game_state.h"

extern const u8 gSpecialAttackEntries[][4];
/* The frame ID selects a descriptor. Its first byte is the action ID. */
s32 Frame_GetAction(s32 i)
{
    if (*(i + gGameState->frameIds) == 0)
        return 0;
    return gSpecialAttackEntries[*(i + gGameState->frameIds) - 1][0];
}
