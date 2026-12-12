#include "global.h"
#include "ui/widgets/scene_input_navigation.h"
// returns TRUE when the grid cursor is on an empty lens slot (columns 0-1) or empty frame entry (other columns)
s32 Lens_GetInventorySlot(s32);
s32 Frame_GetAction(s32);
s32 PauseMenu_IsGridSlotEmpty(struct SceneInputGridView *grid)
{
    s32 slot;
    if (grid->cursorX <= 1) {
        slot = grid->cursorY * 2 + grid->cursorX;
        if (Lens_GetInventorySlot(slot) == -1)
            return TRUE;
    } else {
        slot = grid->cursorY * 3 - 2;
        slot += grid->cursorX;
        if (Frame_GetAction(slot) == 0)
            return TRUE;
    }
    return FALSE;
}
