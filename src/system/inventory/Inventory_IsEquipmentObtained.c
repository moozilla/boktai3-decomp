#include "system/game_state/game_state.h"
// Tests the bit set by Inventory_MarkEquipmentObtained in flags72C/flags730

u32 Inventory_IsEquipmentObtained(s32 bit)
{
    u32 *flags;

    if (bit < 32) {
        flags = &gGameState->flags72C;
    } else {
        flags = &gGameState->flags730;
        bit -= 32;
    }
    return *flags & (1 << bit);
}
