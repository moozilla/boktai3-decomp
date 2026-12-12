#include "global.h"
#include "system/game_state/game_state.h"
// Clears secondary slot equippedSlots[8+index] to -1 if it holds a positive entry; next to Frame_Equip

bool32 Frame_ClearEquippedSlot(s32 index)
{
    s32 count = 0;
    s32 i;
    bool32 result;
    for (i = 0; i < 8; i++) {
        if ((&gGameState->equippedSlots[8])[index] > 0)
            count++;
    }
    if (count > 0) {
        (&gGameState->equippedSlots[8])[index] = -1;
        result = TRUE;
    } else {
        result = FALSE;
    }
    return result;
}
