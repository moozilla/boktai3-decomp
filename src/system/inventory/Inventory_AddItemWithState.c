#include "global.h"
#include "system/game_state/game_state.h"
struct Entry {
    u32 x;
    u16 limit;
    u8 pad[10];
};
extern const struct Entry gItemActionDefinitions[];
s32 Inventory_GetItemId(s32);
void Inventory_SetItemId(s32, s32), Inventory_SetItemPackedState(s32, u32);
u32 Inventory_AddItemWithState(s32 kind, s32 value)
{
    s32 i;
    for (i = 0; i < 16; i++) {
        if (Inventory_GetItemId(i) < 0) {
            Inventory_SetItemId(i, kind);
            if (value < 0)
                value = 0;
            if (gItemActionDefinitions[kind].limit * ITEM_STATE_LIMIT_UNIT < (value & ITEM_STATE_VALUE_MASK))
                value = 0;
            Inventory_SetItemPackedState(i, value);
            return 1;
        }
    }
    return 0;
}
