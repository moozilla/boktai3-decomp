#include "global.h"
#include "ui/widgets/scene_input_navigation.h"
// returns TRUE when the grid cursor is on an empty solar fruit slot (columns 0-1) or empty unlock entry (other columns)
s32 SolarFruit_GetInventorySlot(s32);
s32 GameState_GetUnlockEntry(s32);
s32 PauseMenu_IsGridSlotEmpty(struct SceneInputGridView *grid)
{
    s32 slot;
    if (grid->cursorX <= 1) {
        slot = grid->cursorY * 2 + grid->cursorX;
        if (SolarFruit_GetInventorySlot(slot) == -1)
            return TRUE;
    } else {
        slot = grid->cursorY * 3 - 2;
        slot += grid->cursorX;
        if (GameState_GetUnlockEntry(slot) == 0)
            return TRUE;
    }
    return FALSE;
}
