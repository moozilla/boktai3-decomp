#include "ui/town/shop_tail.h"
void Inventory_SortEquipment(u32);
void Inventory_SortConsumables(u32);
void GameState_SortAccessorySlots(u32);
s32 Shop_TickResetConfirmation(struct Shop *p)
{
    s32 result;
    SceneInputPanel_HighlightPrompt(&p->display, p->highlight.colors);
    result =
        SceneInput_TickChoice(&p->display.sprites[SCENE_PANEL_PROMPT], &p->display.widgetResource,
                              &p->choiceSelection, &p->choiceBlink);
    if (result == 1) {
        Sound_PlaySong(0xDD);
        switch (p->category) {
            case 0:
                Inventory_SortEquipment(0);
                break;
            case 1:
                Inventory_SortConsumables(0);
                break;
            case 2:
                GameState_SortAccessorySlots(0);
                break;
        }
        Shop_BeginBrowse(p);
    } else if (result == 0) {
        Sound_PlaySong(0xDE);
        Shop_BeginBrowse(p);
    }
    return 0;
}
