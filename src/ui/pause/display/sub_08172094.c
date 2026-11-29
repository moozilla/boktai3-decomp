#include "global.h"
#include "ui/widgets/scene_input_navigation.h"
s32 SolarFruit_GetInventorySlot(s32);
s32 GameState_GetUnlockEntry(s32);
s32 sub_08172094(struct SceneInputGridView *grid)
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
