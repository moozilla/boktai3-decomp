#include "global.h"
#include "system/game_state/game_state.h"
void Lens_ClearEquippedSlot(u32 i)
{
    *(gGameState->equippedLensSlots + i) = -1;
}
