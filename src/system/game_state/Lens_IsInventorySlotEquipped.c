#include "global.h"
#include "system/game_state/game_state.h"

u32 Lens_IsInventorySlotEquipped(s32 slot)
{
    s32 i = 0;
    s16 *entry = gGameState->equippedLensSlots;

    for (; i < 8; entry++, i++) {
        if (*entry == slot)
            return 1;
    }
    return 0;
}
