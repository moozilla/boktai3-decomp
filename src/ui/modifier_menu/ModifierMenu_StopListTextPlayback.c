#include "scene/actor/modifier_list.h"

void TextWindow_StopPlayback(s32);

void ModifierMenu_StopListTextPlayback(struct ModifierMenu *menu)
{
    s32 i;
    for (i = 0; i < 6; i++) {
        if (menu->listWindows[i] >= 0)
            TextWindow_StopPlayback(menu->listWindows[i]);
    }
}
