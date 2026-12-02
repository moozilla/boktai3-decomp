#include "scene/actor/modifier_list.h"

s32 TextWindow_Create(u32, u32, u32, u32);
void TextWindow_SetPlaybackRate(s32, u32);
void ModifierMenu_RefreshTextLabels(struct ModifierMenu *);

s32 ModifierMenu_CreateTextWindows(struct ModifierMenu *menu)
{
    s32 *window;
    s32 id;
    s32 i;
    s32 y;
    window = &menu->windowIds[MODIFIER_WINDOW_MAIN];
    *window = id = TextWindow_Create(1, 3, 10, 2);
    if (id < 0)
        return -1;
    TextWindow_SetPlaybackRate(id, 5);
    window = &menu->windowIds[MODIFIER_WINDOW_DETAIL];
    *window = id = TextWindow_Create(1, 6, 0x1c, 6);
    if (id < 0)
        return -1;
    TextWindow_SetPlaybackRate(id, 5);
    for (i = 2, y = 5, window = &menu->windowIds[MODIFIER_WINDOW_LIST_FIRST]; i <= 7; y += 2, window++, i++) {
        *window = id = TextWindow_Create(0xd, y, 0x10, 2);
        if (id < 0)
            return -1;
        TextWindow_SetPlaybackRate(id, 1);
    }
    ModifierMenu_RefreshTextLabels(menu);
#ifdef UBFIX
    // falls off the end; r0 is left over from the label drawing (0x08041453 on hardware,
    // a ROM address), and the caller only tests < 0
    return 0;
#endif
}
