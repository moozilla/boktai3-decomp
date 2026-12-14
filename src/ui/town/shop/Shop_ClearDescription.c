#include "ui/town/shop_panel.h"
void Shop_ClearDescription(struct Shop *p)
{
    p->display.sprites[SCENE_PANEL_BANNER].flags |= 1;
    MessageWindow_Clear();
    ScrollingDialogue_ClearScript();
    SceneInputPanel_ShowItemComparison(&p->display.sprites[SCENE_PANEL_COMPARISON],
                                       &p->display.sprites[SCENE_PANEL_COMPARISON + 1 * 3],
                                       &p->display.widgetResource, 0, -1);
    SceneInputPanel_ShowAttributeComparison(&p->display.sprites[SCENE_PANEL_COMPARISON + 2 * 3],
                                            &p->display.sprites[SCENE_PANEL_COMPARISON + 3 * 3],
                                            &p->display.sprites[SCENE_PANEL_COMPARISON + 4 * 3],
                                            &p->display.widgetResource, -1);
}
