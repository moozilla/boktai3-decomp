#include "global.h"
#include "engine/runtime.h"
#include "engine/ram.h"
#include "system/game_state/game_state.h"
u32 Save_AlignSizeToEightBytes(u32);
u32 Save_GetPrimaryRegionBlock(u32, u32), Save_GetMainStateSize(void);
s32 Save_ReadBlockWithRetries(u32, void *, u32);
u32 Save_ReadMainState(u32 arg)
{
    u32 size = Save_AlignSizeToEightBytes(1024);
    if (Save_ReadBlockWithRetries((u16)Save_GetPrimaryRegionBlock(arg, 0), gGameVariables, size) <
        0)
        return 0;
    size = Save_AlignSizeToEightBytes(Save_GetMainStateSize());
    if (Save_ReadBlockWithRetries((u16)Save_GetPrimaryRegionBlock(arg, 1), gGameState, size) < 0)
        return 0;
    if (gGameState->saveSignature != gSaveStateSignature)
        return 0;
    gSleepResumePending = TRUE;
    return TRUE;
}
