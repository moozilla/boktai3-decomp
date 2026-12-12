#include "global.h"
#include "system/game_state/game_state.h"
void Lens_SetInventorySlot(u32 i, u16 v)
{
    *(i + gGameState->lensIds) = v;
}
