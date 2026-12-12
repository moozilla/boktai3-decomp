#include "global.h"
#include "system/game_state/game_state.h"
void Frame_SetInventorySlot(u32 i, u16 v)
{
    *(i + gGameState->frameIds) = v;
}
