#include "global.h"
#include "system/game_state/game_state.h"
s32 Frame_GetAction(s32 index);
s32 Frame_IsInventorySlotEquipped(s32 value)
{
    s32 i;
    for (i = 0; i < 8; i++) {
        if ((&gGameState->equippedSlots[8])[i] == value && Frame_GetAction(value) > 0)
            return 1;
    }
    return 0;
}
