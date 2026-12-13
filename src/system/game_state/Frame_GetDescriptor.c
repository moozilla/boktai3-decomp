#include "global.h"
#include "system/game_state/game_state.h"
extern u32 gSpecialAttackTable[];
u32 *Frame_GetDescriptor(u32 i)
{
    return &gSpecialAttackTable[*(i + gGameState->frameIds)];
}
