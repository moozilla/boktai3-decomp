#include "global.h"
#include "system/game_state/game_state.h"
void Lens_Equip(s32 value, s32 slot)
{
    s32 i;
    for (i = 0; i < 8; i++) {
        if (*(gGameState->equippedLensSlots + i) == value)
            *(gGameState->equippedLensSlots + i) = -1;
    }
    *(gGameState->equippedLensSlots + slot) = value;
}
