#include "ui/town/shop_states.h"
void Shop_BeginReposition(struct Shop *panel)
{
    SceneInput_SaveSelection(&panel->grid);
    panel->interactionFlags = SHOP_UI_DESCRIPTION | SHOP_UI_CATEGORY | SHOP_UI_CURSOR;
    panel->display.sprites[SCENE_PANEL_SOURCE_CURSOR].position =
        panel->display.sprites[SCENE_PANEL_CURSOR].position;
    SceneInput_SetGridFlags(&panel->grid, SCENE_GRID_NO_CATALOG | SCENE_GRID_NO_BUTTONS);
    Shop_UpdateModePrompt(panel, 1);
    Shop_SetControllerCallback(panel, Shop_TickMoveSelection);
}
