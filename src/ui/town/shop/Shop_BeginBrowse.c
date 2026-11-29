#include "ui/town/shop_states.h"
void Shop_BeginBrowse(struct ShopControlView *panel)
{
    panel->interactionFlags = SHOP_UI_REDRAW_GRID;
    if (panel->pageCount > 1)
        panel->interactionFlags = SHOP_UI_REDRAW_GRID | SHOP_UI_PAGING;
    panel->destination = Shop_FindActionDestination(panel);
    Shop_UpdateModePrompt(panel, 0);
    Shop_SetControllerCallback(panel, (ShopCallback)Shop_TickModeMenu);
}
