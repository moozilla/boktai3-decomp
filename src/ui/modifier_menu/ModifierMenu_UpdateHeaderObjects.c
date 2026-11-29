#include "scene/actor/modifier_list.h"
s32 ModifierMenu_GetHeaderFrame(struct ModifierMenu *);
void ModifierMenu_UpdateHeaderObjects(struct ModifierMenu *menu)
{
    struct ModifierDisplayObject *object;
    switch (menu->state) {
        case 0:
        case 2:
            object = &menu->displays[2];
            Anim_LoadKeyframe(object, &menu->graphicsB, (u16)(menu->mode + 13), 0);
            object->flags &= ~1;
            object = &menu->displays[0];
            Anim_LoadKeyframe(object, &menu->graphicsB, 2, 0);
            object->flags &= ~1;
            object = &menu->displays[1];
            Anim_LoadKeyframe(object, &menu->graphicsB, (u16)(menu->mode + 3), 0);
            object->flags &= ~1;
            object = &menu->displays[3];
            Anim_LoadKeyframe(object, &menu->graphicsB, (u16)(menu->mode + 6), 0);
            object->flags &= ~1;
            break;
        case 1:
            object = &menu->displays[2];
            Anim_LoadKeyframe(object, &menu->graphicsB, (u16)(menu->mode + 13), 0);
            object->flags &= ~1;
            object = &menu->displays[0];
            object->flags |= 1;
            object = &menu->displays[1];
            object->flags |= 1;
            object = &menu->displays[3];
            Anim_LoadKeyframe(object, &menu->graphicsB, (u16)ModifierMenu_GetHeaderFrame(menu), 0);
            object->flags &= ~1;
            break;
    }
}
