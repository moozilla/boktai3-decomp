#include "global.h"
#include "engine/engine.h"
#include "system/game_state/game_state.h"
void GameState_ClearAccessorySlot(s32 slot);
void Inventory_SetAccessoryEntry(s32 slot, s32 value);
/* Start a fresh accessory list. The -a values are item IDs, while -e
 * supplies four indices into the inventory just populated. */
void GameState_LoadAccessoriesFromScript(void)
{
    s32 i, count;
    for (i = 0; i <= 1; i++)
        *(gGameState->discoveredAccessories + i) = 0;
    for (i = 0; i <= 47; i++)
        GameState_ClearAccessorySlot(i);
    for (i = 0; i <= 3; i++)
        *(gGameState->equippedAccessorySlots + i) = -1;
    if (Script_SeekToKeyword('n'))
        count = Script_GetValue();
    else
        count = 0;
    if (count > 0) {
        if (Script_SeekToKeyword('a'))
            for (i = 0; i < count; i++)
                Inventory_SetAccessoryEntry(i, Script_GetValue());
        if (Script_SeekToKeyword('e'))
            for (i = 0; i <= 3; i++)
                *(gGameState->equippedAccessorySlots + i) = Script_GetValue();
    }
}
