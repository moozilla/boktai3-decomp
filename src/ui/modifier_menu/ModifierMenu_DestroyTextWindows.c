#include "scene/actor/modifier_list.h"

void TextWindow_Destroy(s32);

void ModifierMenu_DestroyTextWindows(struct ModifierMenu *menu)
{
    s32 *windows = menu->windowIds;
    s32 i;
    for (i = 0; i < MODIFIER_WINDOW_COUNT; i++) {
        if (windows[i] >= 0) {
            TextWindow_Destroy(windows[i]);
            windows[i] = -1;
        }
    }
}
