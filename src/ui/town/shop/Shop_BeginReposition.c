#include "ui/town/shop_states.h"
void Shop_BeginReposition(struct ShopControlView *panel)
{
    SceneInput_SaveSelection(&panel->grid);
    panel->interactionFlags = SHOP_UI_DESCRIPTION | SHOP_UI_CATEGORY | SHOP_UI_CURSOR;
    panel->display.category.position = panel->display.compareA.position;
    SceneInput_SetGridFlags(&panel->grid, SCENE_GRID_NO_CATALOG | SCENE_GRID_NO_BUTTONS);
    Shop_UpdateModePrompt(panel, 1);
    Shop_SetControllerCallback(panel, (ShopCallback)Shop_TickMoveSelection);
}
