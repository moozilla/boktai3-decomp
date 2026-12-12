#include "ui/town/shop_item_values.h"
s32 SceneItemValue_CalculateAccessory(u32 slot)
{
    return Div(SceneItemValue_GetAccessoryBaseValue(Inventory_GetAccessoryId(slot)) * 50, 100);
}
