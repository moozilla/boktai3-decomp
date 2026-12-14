#include "ui/town/shop_tail.h"
#include "ui/town/shop_panel.h"
void SceneInputPanel_SetMeterGlyph(struct SceneInputPanel *, u32, u32);
void Shop_PopulateEquipmentGrid(struct Shop *);
void Shop_PopulateItemGrid(struct Shop *);
void Shop_PopulateAccessoryGrid(struct Shop *);
void Shop_RefreshCatalogDisplay(struct Shop *p)
{
    struct Shop *display = p;
    struct Shop *pages = p;
    Shop_BeginBrowse(p);
    SceneInputPanel_SetMeterGlyph(&p->display, pages->page, pages->pageCount);
    switch (p->category) {
        case 0:
            Shop_PopulateEquipmentGrid(display);
            break;
        case 1:
            Shop_PopulateItemGrid(display);
            break;
        case 2:
            Shop_PopulateAccessoryGrid(display);
            break;
    }
    SceneInputPanel_ShowItemComparison(&display->display.sprites[SCENE_PANEL_COMPARISON],
                                       &display->display.sprites[SCENE_PANEL_COMPARISON + 1 * 3],
                                       &display->display.widgetResource, 0, -1);
    SceneInputPanel_ShowAttributeComparison(
        &display->display.sprites[SCENE_PANEL_COMPARISON + 2 * 3],
        &display->display.sprites[SCENE_PANEL_COMPARISON + 3 * 3],
        &display->display.sprites[SCENE_PANEL_COMPARISON + 4 * 3], &display->display.widgetResource,
        -1);
}
