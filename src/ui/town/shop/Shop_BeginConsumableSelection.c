#include "ui/town/shop_states.h"
void Shop_BeginConsumableSelection(struct ShopControlView *panel)
{
    Shop_BeginActionSelection(panel, 1);
    SceneInput_SetGridFlags(&panel->grid, SCENE_GRID_NO_CATALOG | SCENE_GRID_NO_BUTTONS);
    Shop_UpdateModePrompt(panel, 1);
}
