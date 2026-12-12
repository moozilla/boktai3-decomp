#include "global.h"
#include "system/game_state/game_state.h"
void Lens_SetInventorySlot(s32, s32);
s32 Lens_Add(s32 value)
{
    s32 i;
    for (i = 0; i < 8; i++) {
        if (gGameState->lensIds[i] == value)
            return 0;
    }
    for (i = 0; i < 8; i++) {
        if (*(i + gGameState->lensIds) == -1) {
            Lens_SetInventorySlot(i, value);
            return 1;
        }
    }
    return 0;
}
