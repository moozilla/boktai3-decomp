#include "global.h"

#include "scene/actor/modifier_list.h"

void ModifierMenu_InitHeaderBackdrop(struct ModifierMenu *menu)
{
    struct ModifierDisplayObject *object = &menu->displays[4];
    Anim_LoadKeyframe(object, &menu->graphicsB, 1, 0);
    object->flags &= ~1;
}
