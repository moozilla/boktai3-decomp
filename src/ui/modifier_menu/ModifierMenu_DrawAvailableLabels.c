#include "scene/actor/modifier_list.h"
u32 Modifier_ReadPackedValue(u32, s32);
void TextWindow_SetBounds(s32, s32, s32, s32, s32);
s32 TextWindow_StartPlayback(u32);
static inline void ModifierMenu_DrawLabelRows(struct ModifierMenu *menu, u32 available,
                                              u32 sourceIndex, s32 item)
{
    u32 row;
    s32 y;
    const u8 **sources;
    const u8 **selectedSource;
    s32 *window;
    row = 2;
    sources = menu->textSources;
    selectedSource = &sources[sourceIndex];
    window = &menu->windowIds[MODIFIER_WINDOW_LIST_FIRST];
    y = 5;
    do {
        u32 bit = row - 2;
        TextWindow_SetBounds(*window, 13, y, 16, 2);
        if (available & (1 << bit)) {
            TextWindow_SetScript(*window, *selectedSource);
            TextWindow_Refresh(*window, item);
        } else {
            TextWindow_SetScript(*window, *sources);
            TextWindow_Refresh(*window, 4);
        }
        TextWindow_StartPlayback(*window++);
        item++;
        y += 2;
        row++;
    } while (row <= 7);
}

void ModifierMenu_DrawAvailableLabels(struct ModifierMenu *menu)
{
    u32 available = 0;
    u32 sourceIndex = 7;
    s32 item = 0;
    switch (menu->mode) {
        case 0:
            available = Modifier_ReadPackedValue(menu->choice.cursor.category, 0);
            sourceIndex = menu->choice.cursor.category + 1;
            break;
        case 1:
            available = Modifier_ReadPackedValue(4, menu->choice.cursor.category);
            sourceIndex = 5;
            item = menu->choice.cursor.category * 6;
            break;
        case 2:
            available = Modifier_ReadPackedValue(5, menu->choice.cursor.category);
            sourceIndex = 6;
            item = menu->choice.cursor.category * 6;
            break;
    }
    ModifierMenu_DrawLabelRows(menu, available, sourceIndex, item);
}
