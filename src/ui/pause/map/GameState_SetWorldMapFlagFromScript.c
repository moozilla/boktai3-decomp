#include "global.h"
#include "system/game_state/game_state.h"
s32 Script_SeekToKeyword(s32);
s32 Script_GetValue(void);
void GameState_SetWorldMapFlagFromScript(void)
{
    if (Script_SeekToKeyword(0x69) == 0)
        return;
    gGameState->unk5BC |= 1 << Script_GetValue();
}
