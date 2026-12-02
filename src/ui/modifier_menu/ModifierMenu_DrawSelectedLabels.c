#include "scene/actor/modifier_list.h"
u32 Modifier_TestSelection(struct ModifierSelection *, s32);
void TextWindow_SetBounds(s32, s32, s32, s32, s32);
s32 TextWindow_StartPlayback(u32);
void ModifierMenu_DrawSelectedLabels(struct ModifierMenu *menu)
{
    struct ModifierSelection *current = &menu->current;
    s32 *window;
    s32 count;
    s32 id;
    s32 y;
    switch (menu->mode) {
        case 0:
            if (menu->state == 2) {
                window = &menu->windowIds[MODIFIER_WINDOW_DETAIL];
                TextWindow_SetBounds(*window, 1, 6, 28, 6);
                TextWindow_SetScript(*window, menu->textSources[0]);
                TextWindow_Refresh(*window, 7);
                TextWindow_StartPlayback(*window);
            }
            break;
        case 1:
            count = 0;
            for (id = 0, window = &menu->windowIds[MODIFIER_WINDOW_LIST_FIRST], y = 4; id < 32; id++) {
                if (Modifier_TestSelection(current, id)) {
                    TextWindow_SetBounds(*window, 13, y, 16, 2);
                    TextWindow_SetScript(*window, menu->textSources[5]);
                    TextWindow_Refresh(*window, id);
                    TextWindow_StartPlayback(*window++);
                    y += 2;
                    if (++count >= current->count)
                        break;
                }
            }
            for (id = count; id < current->capacity; id++) {
                window = &menu->windowIds[MODIFIER_WINDOW_LIST_FIRST + id];
                TextWindow_SetBounds(*window, 13, id * 2 + 4, 16, 2);
                TextWindow_SetScript(*window, menu->textSources[0]);
                TextWindow_Refresh(*window, 5);
                TextWindow_StartPlayback(*window);
            }
            break;
        case 2:
            for (id = 0; id < 1; id++) {
                s32 item = current->secondaryId;
                if (item >= 0) {
                    window = &menu->windowIds[MODIFIER_WINDOW_LIST_FIRST];
                    TextWindow_SetBounds(*window, 13, 4, 16, 2);
                    TextWindow_SetScript(*window, menu->textSources[6]);
                    TextWindow_Refresh(*window, item);
                    TextWindow_StartPlayback(*window);
                }
            }
            break;
    }
}
