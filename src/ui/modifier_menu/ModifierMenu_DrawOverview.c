#include "scene/actor/modifier_list.h"
void ModifierMenu_DrawFirstSourceStats(struct ModifierMenu *);
void ModifierMenu_DrawSecondSourceStats(struct ModifierMenu *);
void ModifierMenu_DrawThirdSourceStats(struct ModifierMenu *);
void ModifierMenu_DrawFourthSourceStats(struct ModifierMenu *);
void ModifierMenu_DrawOverview(struct ModifierMenu *menu)
{
    struct ModifierDisplayObject *object;
    s32 index;
    menu->preview.view.parts[2].flags &= ~1;
    object = &menu->displays[8];
    object->flags |= 1;
    object = &menu->displays[13];
    object->flags &= ~1;
    object = &menu->displays[5];
    object->flags |= 1;
    object = &menu->displays[6];
    object->flags |= 1;
    object = &menu->displays[7];
    object->flags |= 1;
    for (index = 14; index < 18; index++)
        menu->displays[index].flags |= 1;
    for (index = 9; index < 13; index++)
        menu->displays[index].flags |= 1;
    if (menu->mode == 0) {
        for (index = 9; index < 12; index++) {
            object = &menu->displays[index];
            Anim_LoadKeyframe(object, &menu->graphicsB, (u16)index, 0);
            object->flags &= ~1;
            object->x = 8;
            object->y = 0;
        }
        ModifierMenu_DrawFirstSourceStats(menu);
        ModifierMenu_DrawSecondSourceStats(menu);
        ModifierMenu_DrawThirdSourceStats(menu);
        ModifierMenu_DrawFourthSourceStats(menu);
    }
}
