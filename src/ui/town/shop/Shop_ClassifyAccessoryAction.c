#include "system/inventory/accessory.h"
#include "ui/town/shop_control.h"
s32 Shop_ClassifyAccessoryAction(struct ShopControlView *panel)
{
    s32 result;
    s32 item;
    if (panel->grid.selection > 15) {
        s32 pageIndex = (panel->page << 3) - 16;
        item = ((struct ShopCatalogView *)panel)->entries[pageIndex + panel->grid.selection];
        result = 1;
        if (item < 0)
            result = 0;
        else if (gGameState->solarBankBalance < SceneItemValue_GetAccessoryBaseValue(item))
            result = 0;
        else if (panel->destination < 0)
            result = 0;
    } else {
        item = *(gGameState->accessoryIds + panel->grid.selection);
        if (GameState_IsAccessorySlotEquipped(panel->grid.selection))
            result = 0;
        else if (item < 0)
            result = 0;
        else {
            s32 value = GameState_GetAccessoryDefinition(item)->baseValue;
            result = -1;
            if (!value)
                result = 0;
        }
    }
    return result;
}
