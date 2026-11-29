#include "global.h"
#include "ui/save/save_menu.h"
void TextWindow_Clear(u32);

void sub_0810FA0C(struct SaveMenu *menu)
{
    s32 *windows = &menu->windows[0];
    s32 i;
    for (i = 0; i < 8; i++)
        TextWindow_Clear(menu->windows[i]);
}
