#include "global.h"
#include "ui/widgets/scene_input_navigation.h"
// returns whether the solar fruit slot or unlock entry under the grid cursor is equipped
s32 GameState_HasUnlockedInventoryEntry(s32);
s32 SolarFruit_IsInventorySlotEquipped(s32);
s32 PauseMenu_IsGridSlotEquipped(struct SceneInputGridView *grid)
{
    s32 slot;
    if (grid->cursorX <= 1) {
        slot = grid->cursorY * 2 + grid->cursorX;
        return SolarFruit_IsInventorySlotEquipped(slot);
    } else {
        slot = grid->cursorY * 3 - 2;
        slot += grid->cursorX;
        return GameState_HasUnlockedInventoryEntry(slot);
    }
}
