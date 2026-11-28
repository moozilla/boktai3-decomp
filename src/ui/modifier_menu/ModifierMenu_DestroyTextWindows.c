#include "scene/actor/modifier_list.h"

void TextWindow_Destroy(s32);

void ModifierMenu_DestroyTextWindows(struct ModifierMenu *menu)
{
    s32 i;
    for (i = 0; i < 8; i++) {
        if ((&menu->mainWindow)[i] >= 0) {
            TextWindow_Destroy((&menu->mainWindow)[i]);
            (&menu->mainWindow)[i] = -1;
        }
    }
}
