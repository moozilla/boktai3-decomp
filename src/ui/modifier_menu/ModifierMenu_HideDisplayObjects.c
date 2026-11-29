#include "scene/actor/modifier_list.h"

void ModifierMenu_HideDisplayObjects(struct ModifierMenu *menu)
{
    s32 i;
    for (i = 0; i < 18; i++)
        menu->displays[i].flags |= 1;
    for (i = 0; i < 5; i++)
        menu->preview.view.parts[i].flags |= 1;
}
