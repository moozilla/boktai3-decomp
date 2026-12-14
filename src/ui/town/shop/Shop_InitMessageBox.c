#include "ui/town/shop_catalog.h"
#include "ui/town/shop_panel.h"
void ScrollingDialogue_RequestShow(void);
void MessageWindow_SetPalette(s32);
void Shop_InitMessageBox(struct Shop *p)
{
    if (Script_SeekToKeyword(0x73))
        p->messageText = Script_GetTextSourcePc();
    ScrollingDialogue_RequestShow();
    MessageWindow_SetBounds(0, 16, 30, 2);
    MessageWindow_SetDisplayMode(1);
    MessageWindow_SetPalette(0x81B);
}
