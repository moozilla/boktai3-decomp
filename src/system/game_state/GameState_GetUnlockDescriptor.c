#include "global.h"
#include "system/game_state/game_state.h"
extern u32 gSpecialAttackTable[];
u32 *GameState_GetUnlockDescriptor(u32 i)
{
    return &gSpecialAttackTable[*(i + gGameState->table4C0)];
}
