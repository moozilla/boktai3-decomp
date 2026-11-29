#include "scene/actor/modifier_list.h"
void ModifierMenu_DrawFirstSourceStats(struct ModifierMenu *);
void ModifierMenu_DrawSecondSourceStats(struct ModifierMenu *);
void ModifierMenu_DrawThirdSourceStats(struct ModifierMenu *);
void ModifierMenu_DrawFourthSourceStats(struct ModifierMenu *);
u32 Modifier_TestSelection(struct ModifierSelection *, s32);
void ModifierMenu_PositionSelectionMarker(struct ModifierDisplayObject *, u32);
s32 Mod(s32, s32);
void ModifierMenu_DrawPendingChoice(struct ModifierMenu *menu)
{
    struct ModifierSelection *current = &menu->current;
    struct ModifierDisplayObject *object;
    s32 i;
    s32 start;
    s32 end;
    menu->preview.view.parts[2].flags |= 1;
    object = &menu->displays[8];
    Anim_LoadKeyframe(object, &menu->graphicsB, 29, 0);
    object->flags &= ~1;
    object->y = menu->choice.cursor.index << 4;
    object = &menu->displays[13];
    object->flags |= 1;
    object = &menu->displays[5];
    object->flags &= ~1;
    object = &menu->displays[6];
    object->flags &= ~1;
    object = &menu->displays[7];
    object->flags &= ~1;
    for (i = 9; i < 13; i++)
        menu->displays[i].flags |= 1;
    for (i = 14; i < 18; i++)
        menu->displays[i].flags |= 1;
    switch (menu->mode) {
        case 0: {
            if (menu->choice.cursor.category == 0) {
                object = &menu->displays[9];
                object->x = -96;
                object->y = 72;
                Anim_LoadKeyframe(object, &menu->graphicsB, 9, 0);
                ModifierMenu_DrawFirstSourceStats(menu);
            } else if (menu->choice.cursor.category == 1) {
                object = &menu->displays[10];
                object->x = -96;
                object->y = 56;
                Anim_LoadKeyframe(object, &menu->graphicsB, 10, 0);
                ModifierMenu_DrawSecondSourceStats(menu);
            } else if (menu->choice.cursor.category == 2) {
                object = &menu->displays[11];
                object->x = -96;
                object->y = 24;
                Anim_LoadKeyframe(object, &menu->graphicsB, 11, 0);
                ModifierMenu_DrawThirdSourceStats(menu);
            } else {
                object = &menu->displays[12];
                object->x = 0;
                object->y = 0;
                Anim_LoadKeyframe(object, &menu->graphicsB, 12, 0);
                ModifierMenu_DrawFourthSourceStats(menu);
            }
            object->flags &= ~1;
            object = &menu->displays[14];
            if (menu->choice.cursor.category == 3) {
                if (menu->current.sourceIds[3] < 0)
                    object->flags |= 1;
                else {
                    object->flags &= ~1;
                    ModifierMenu_PositionSelectionMarker(object, current->sourceIds[menu->choice.cursor.category]);
                }
            } else {
                object->flags &= ~1;
                ModifierMenu_PositionSelectionMarker(object, current->sourceIds[menu->choice.cursor.category]);
            }
            break;
        }

        case 1: {
            object = &menu->displays[10];
            object->x = -96;
            object->y = 56;
            ModifierMenu_DrawSecondSourceStats(menu);
            object->flags &= ~1;
            object = &menu->displays[14];
            start = menu->choice.cursor.category * 6;
            end = start + 6;
            for (i = start; i < end; i++) {
                if (Modifier_TestSelection(current, i)) {
                    object->flags &= ~1;
                    ModifierMenu_PositionSelectionMarker(object, Mod(i, 6));
                    object++;
                }
            }

            break;
        }

        case 2: {
            object = &menu->displays[10];
            object->x = -96;
            object->y = 56;
            ModifierMenu_DrawSecondSourceStats(menu);
            object->flags &= ~1;
            object = &menu->displays[14];
            start = menu->choice.cursor.category * 6;
            end = start + 6;
            if ((current->secondaryId >= start) && (current->secondaryId < end)) {
                object->flags &= ~1;
                ModifierMenu_PositionSelectionMarker(object, Mod(current->secondaryId, 6));
            }
            break;
        }
    }
}
