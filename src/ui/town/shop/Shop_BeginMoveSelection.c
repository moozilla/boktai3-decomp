#include "ui/town/shop_states.h"
void Shop_BeginMoveSelection(struct ShopControlView *panel)
{
    Shop_BeginActionSelection(panel, 0);
    panel->interactionFlags |= SHOP_UI_VALUE;
    if (panel->pageCount > 1)
        panel->interactionFlags |= SHOP_UI_PAGING;
    SceneInput_SetGridFlags(&panel->grid, SCENE_GRID_NO_BUTTONS);
    Shop_UpdateModePrompt(panel, 1);
}
