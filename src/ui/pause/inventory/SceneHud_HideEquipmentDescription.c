#include "global.h"
// sets the description-dirty bit clears the message window and dialogue script and requests the dialogue hidden; called by equipment detail and selectio
void MessageWindow_Clear(void);
void ScrollingDialogue_ClearScript(void);
void ScrollingDialogue_RequestHide(void);
void SceneHud_HideEquipmentDescription(u8 *p)
{
    u32 *q = (u32 *)(p + 0x2A40);
    q[2] |= 1;
    MessageWindow_Clear();
    ScrollingDialogue_ClearScript();
    ScrollingDialogue_RequestHide();
}
