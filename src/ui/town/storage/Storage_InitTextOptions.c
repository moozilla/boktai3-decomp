#include "global.h"
struct Storage {
    u8 pad0[0x1734];
    u32 itemText, equipmentText, consumableText, menuText;
};
s32 Script_SeekToKeyword(u32);
u32 Script_GetTextSourcePc(void);
void ScrollingDialogue_RequestShow(void);
s32 MessageWindow_SetBounds(s32, s32, s32, s32);
s32 MessageWindow_SetDisplayMode(s32);
void MessageWindow_SetPalette(int);
void Storage_InitTextOptions(struct Storage *p)
{
    if (Script_SeekToKeyword('i'))
        p->itemText = Script_GetTextSourcePc();
    if (Script_SeekToKeyword('w'))
        p->equipmentText = Script_GetTextSourcePc();
    if (Script_SeekToKeyword('a'))
        p->consumableText = Script_GetTextSourcePc();
    if (Script_SeekToKeyword('s'))
        p->menuText = Script_GetTextSourcePc();
    ScrollingDialogue_RequestShow();
    MessageWindow_SetBounds(0, 16, 30, 2);
    MessageWindow_SetDisplayMode(1);
    MessageWindow_SetPalette(0x81b);
}
