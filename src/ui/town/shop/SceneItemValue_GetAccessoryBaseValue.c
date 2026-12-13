#include "system/inventory/accessory.h"
#include "ui/town/shop_item_values.h"
s32 SceneItemValue_GetAccessoryBaseValue(u32 index)
{
    return GameState_GetAccessoryDefinition(index)->baseValue;
}
