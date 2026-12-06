#include "global.h"
// sets the description-dirty bit and clears the message window and dialogue script
void MessageWindow_Clear(void);
void ScrollingDialogue_ClearScript(void);
void PauseInventory_ClearDescription(u8 *p)
{
    u32 *q = (u32 *)(p + 0x2A40);
    q[2] |= 1;
    MessageWindow_Clear();
    ScrollingDialogue_ClearScript();
}
