#include "ui/town/shop_actions.h"
#include "system/game_state/game_state.h"
u32 Selection_GetDisplayFrame(s32);
void Shop_BeginItemRemoveMove(struct Shop *panel)
{
    struct ContactPosition starts[2], targets[2];
    u32 enabled[2], frames[2], attributes[2];
    enabled[0] = 1;
    panel->display.sprites[SCENE_PANEL_INVENTORY + panel->grid.savedSelection].flags |= 1;
    frames[0] = Selection_GetDisplayFrame(Inventory_GetItemId(panel->grid.savedSelection));
    attributes[0] = 0x373;
    SceneInput_GetGridPosition(&starts[0], panel->grid.savedSelection);
    SceneInput_GetGridPosition(&targets[0], 24);
    enabled[1] = 0;
    frames[1] = 0x151;
    attributes[1] = 0x373;
    starts[1].x = 0;
    starts[1].y = 0;
    starts[1].z = 0;
    targets[1].x = 0;
    targets[1].y = 0;
    targets[1].z = 0;
    SceneInput_BeginPairTransition(&panel->transition, enabled, starts, targets, frames, attributes,
                                   12);
    Sound_PlaySong(0x38A);
}
