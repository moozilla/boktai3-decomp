#include "system/inventory/accessory.h"
const struct AccessoryDefinition *GameState_GetAccessoryDefinition(u32 id)
{
    if (id >= ACCESSORY_COUNT)
        return NULL;
    return &gAccessoryDefinitions[id];
}
