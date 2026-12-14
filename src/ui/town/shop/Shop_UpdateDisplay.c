#include "ui/town/shop_tail.h"
#include "ui/town/shop_panel.h"
#include "ui/town/shop_catalog.h"
#include "ui/pause/scene_hud_display.h"
void SceneInput_PositionCursor(struct SceneInputGrid *, struct AnimSprite *);
void SceneHud_HideFourDigits(struct SceneInputPanel *);
void SceneInputPanel_TickHighlight(struct SceneInputHighlight *);
void SceneInputPanel_SetMeterGlyph(struct SceneInputPanel *, u32, u32);
void Shop_PopulateEquipmentGrid(struct Shop *);
void Shop_PopulateItemGrid(struct Shop *);
void Shop_PopulateAccessoryGrid(struct Shop *);
void Shop_RefreshEquipmentValue(struct Shop *);
void Shop_RefreshItemValue(struct Shop *);
void Shop_RefreshAccessoryValue(struct Shop *);
void Shop_ShowEquipmentDescription(struct Shop *);
void Shop_ShowItemDescription(struct Shop *);
void Shop_ShowAccessoryDescription(struct Shop *);
void Shop_ClearDescription(struct Shop *);
void Shop_UpdateDisplay(struct Shop *p)
{
    if ((p->interactionFlags & 3) == 1) {
        ++p->blinkFrame;
        if ((p->blinkFrame >> 5) & 1) {
            p->display.sprites[SCENE_PANEL_PAGE_LEFT].flags |= 1;
            p->display.sprites[SCENE_PANEL_PAGE_RIGHT].flags |= 1;
        } else {
            p->display.sprites[SCENE_PANEL_PAGE_LEFT].flags &= ~1;
            p->display.sprites[SCENE_PANEL_PAGE_RIGHT].flags &= ~1;
        }
    } else {
        p->display.sprites[SCENE_PANEL_PAGE_LEFT].flags |= 1;
        p->display.sprites[SCENE_PANEL_PAGE_RIGHT].flags |= 1;
    }
    if (p->interactionFlags & SHOP_UI_CURSOR) {
        SceneInput_PositionCursor(&p->grid, &p->display.sprites[SCENE_PANEL_CURSOR]);
        p->display.sprites[SCENE_PANEL_CURSOR].flags &= ~1;
    } else {
        p->display.sprites[SCENE_PANEL_CURSOR].flags |= 1;
    }
    if (p->interactionFlags & SHOP_UI_CATEGORY)
        p->display.sprites[SCENE_PANEL_SOURCE_CURSOR].flags &= ~1;
    else
        p->display.sprites[SCENE_PANEL_SOURCE_CURSOR].flags |= 1;
    if (!(p->interactionFlags & SHOP_UI_VALUE))
        SceneHud_HideFourDigits(&p->display);
    if (p->interactionFlags & SHOP_UI_REDRAW_GRID) {
        switch (p->category) {
            case 0:
                Shop_PopulateEquipmentGrid(p);
                break;
            case 1:
                Shop_PopulateItemGrid(p);
                break;
            case 2:
                Shop_PopulateAccessoryGrid(p);
                break;
        }
    }
    if (p->interactionFlags & (SHOP_UI_REDRAW_GRID | SHOP_UI_REDRAW_INFO)) {
        switch (p->category) {
            case 0:
                if (p->interactionFlags & SHOP_UI_VALUE)
                    Shop_RefreshEquipmentValue(p);
                if (p->interactionFlags & SHOP_UI_DESCRIPTION)
                    Shop_ShowEquipmentDescription(p);
                else
                    Shop_ClearDescription(p);
                break;
            case 1:
                if (p->interactionFlags & SHOP_UI_VALUE)
                    Shop_RefreshItemValue(p);
                if (p->interactionFlags & SHOP_UI_DESCRIPTION)
                    Shop_ShowItemDescription(p);
                else
                    Shop_ClearDescription(p);
                break;
            case 2:
                if (p->interactionFlags & SHOP_UI_VALUE)
                    Shop_RefreshAccessoryValue(p);
                if (p->interactionFlags & SHOP_UI_DESCRIPTION)
                    Shop_ShowAccessoryDescription(p);
                else
                    Shop_ClearDescription(p);
                break;
        }
    }
    p->interactionFlags &= 0x3F;
    SceneInputPanel_SetMeterGlyph(&p->display, p->page, p->pageCount);
    SceneInputPanel_TickHighlight(&p->highlight);
}
