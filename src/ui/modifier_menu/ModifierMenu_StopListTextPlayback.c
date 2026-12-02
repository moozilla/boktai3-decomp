#include "scene/actor/modifier_list.h"

void TextWindow_StopPlayback(s32);

void ModifierMenu_StopListTextPlayback(struct ModifierMenu *menu)
{
    s32 i;
    for (i = 0; i < 6; i++) {
        if (menu->windowIds[MODIFIER_WINDOW_LIST_FIRST + i] >= 0)
            TextWindow_StopPlayback(menu->windowIds[MODIFIER_WINDOW_LIST_FIRST + i]);
    }
}
