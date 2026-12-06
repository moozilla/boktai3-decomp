#include "global.h"
#include "ui/pause/scene_hud_display.h"
s32 Inventory_GetConsumableId(s32);
void PauseInventory_ClearDescription(void *);
void MessageWindow_Clear(void);
void ScrollingDialogue_ClearScript(void);
void MessageWindow_SetDisplayMode(s32);
void MessageWindow_SetMessageTable(u32);
void MessageWindow_SetBounds(s32, s32, s32, s32);
void MessageWindow_ShowMessage(s32);
void ScrollingDialogue_RequestShow(void);
void PauseInventory_RefreshConsumableDescription(struct SceneHudState *p)
{
    s32 r;
    if (p->actionCursor <= 15) {
        r = Inventory_GetConsumableId(p->actionCursor);
        if (r == 255) {
            r = -1;
            PauseInventory_ClearDescription(p);
        }
    } else {
        PauseInventory_ClearDescription(p);
        r = -1;
    }
    p->actionAnimation.flags |= 1;
    if (r < 0) {
        MessageWindow_Clear();
        ScrollingDialogue_ClearScript();
    } else {
        s32 text;
        p->actionAnimation.flags &= ~1;
        Anim_LoadKeyframe(&p->actionAnimation, &p->motionResource, 0xcf, 1);
        MessageWindow_SetDisplayMode(1);
        MessageWindow_SetMessageTable(p->optionAScript);
        MessageWindow_SetBounds(2, 16, 28, 2);
        MessageWindow_ShowMessage(r);
        ScrollingDialogue_RequestShow();
        text = Script_ParseStringRef(p->optionAScript) + 0x30;
        ScrollingDialogue_SetScript(Text_LookupString(text + r));
    }
}
