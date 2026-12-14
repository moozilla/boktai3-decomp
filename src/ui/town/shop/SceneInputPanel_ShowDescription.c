#include "ui/town/shop_states.h"
#include "ui/dialogue/message_window.h"
#include "ui/dialogue/scrolling_dialogue.h"
void SceneInputPanel_ShowDescription(struct Shop *panel, s32 mode, const void *unusedText,
                                     s32 unusedItem)
{
    ScrollingDialogue_ClearScript();
    panel->display.sprites[SCENE_PANEL_BANNER].flags |= 1;
    MessageWindow_SetMessageTable(panel->messageText);
    MessageWindow_SetBounds(0, 16, 30, 2);
    MessageWindow_SetDisplayMode(1);
    MessageWindow_ShowMessage(mode);
}
