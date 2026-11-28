#include "global.h"

#include "scene/actor/modifier_list.h"
void ModifierMenu_PositionSelectionMarker(struct ModifierDisplayObject *object, u32 row)
{
    object->x = 0x58;
    object->y = (row << 4) + 0x23;
}
