#include "ui/town/shop_control.h"
s32 Shop_ClassifyItemAction(struct ShopControlView *panel)
{
    s32 result;
    s32 item;
    if (panel->grid.selection > 15) {
        s32 pageIndex = (panel->page << 3) - 16;
        item =
            ((struct ShopCatalogView *)panel)->entries[pageIndex + panel->grid.selection];
        result = 1;
        if (item < 0 || gGameState->solarBankBalance < (s32)SceneItemValue_GetItemBaseValue(item) ||
            panel->destination < 0)
            result = 0;
    } else {
        item = Inventory_GetItemId(panel->grid.selection);
        result = -1;
        if (item < 0)
            result = 0;
    }
    return result;
}
