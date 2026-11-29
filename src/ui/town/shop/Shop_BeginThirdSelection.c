#include "ui/town/shop_states.h"
void Shop_BeginThirdSelection(struct ShopControlView *panel)
{
    Shop_BeginActionSelection(panel, 3);
    panel->interactionFlags |= SHOP_UI_REDRAW_INFO;
    SceneInput_SetGridFlags(&panel->grid, SCENE_GRID_NO_CATALOG | SCENE_GRID_NO_BUTTONS);
    Shop_UpdateModePrompt(panel, 1);
}
