#include "global.h"
#include "ui/widgets/scene_input_navigation.h"
// returns whether the lens slot or frame entry under the grid cursor is equipped
s32 Frame_IsInventorySlotEquipped(s32);
s32 Lens_IsInventorySlotEquipped(s32);
s32 PauseMenu_IsGridSlotEquipped(struct SceneInputGridView *grid)
{
    s32 slot;
    if (grid->cursorX <= 1) {
        slot = grid->cursorY * 2 + grid->cursorX;
        return Lens_IsInventorySlotEquipped(slot);
    } else {
        slot = grid->cursorY * 3 - 2;
        slot += grid->cursorX;
        return Frame_IsInventorySlotEquipped(slot);
    }
}
