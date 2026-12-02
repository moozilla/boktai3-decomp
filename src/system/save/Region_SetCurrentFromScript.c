#include "system/game_state/game_state.h"
#include "engine/ram.h"
s32 Script_GetValue(void);
void Region_SetCurrentFromScript(void)
{
    gGameState->region = Script_GetValue();
    gRegionOverride = 1;
}
