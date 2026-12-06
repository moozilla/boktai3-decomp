#include "global.h"
#include "ui/save/save_menu.h"
// Clears the eight score panel text windows
void TextWindow_Clear(u32);

void LinkScorePanel_ClearTextWindows(struct SaveMenu *menu)
{
    s32 i;
    for (i = 0; i < 8; i++)
        TextWindow_Clear(menu->windows[i]);
}
