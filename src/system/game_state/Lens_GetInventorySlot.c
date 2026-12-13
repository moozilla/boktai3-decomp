#include "global.h"
#include "system/game_state/game_state.h"
s32 Lens_GetInventorySlot(u32 i)
{
    return *(i + gGameState->lensIds);
}
