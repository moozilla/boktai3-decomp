#include "ui/town/shop_tail.h"
void Shop_BeginRemovalTransition(struct Shop *);
void Shop_BeginAlternateAccessorySelection(struct Shop *);
s32 Shop_TickDiscardConfirmation(struct Shop *p)
{
    s32 result;
    SceneInputPanel_HighlightPrompt(&p->display, p->highlight.colors);
    result =
        SceneInput_TickChoice(&p->display.sprites[SCENE_PANEL_PROMPT], &p->display.widgetResource,
                              &p->choiceSelection, &p->choiceBlink);
    if (result == 1)
        Shop_BeginRemovalTransition(p);
    else if (result == 0) {
        Sound_PlaySong(0xDE);
        Shop_BeginAlternateAccessorySelection(p);
    }
    return 0;
}
