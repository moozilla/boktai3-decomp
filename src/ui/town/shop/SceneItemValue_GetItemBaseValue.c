#include "ui/town/shop_item_values.h"
extern const struct SceneValueItemDefinition gItemActionDefinitions[];
u32 SceneItemValue_GetItemBaseValue(s32 index)
{
    return gItemActionDefinitions[index].baseValue;
}
