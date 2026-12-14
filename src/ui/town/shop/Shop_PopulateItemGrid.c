#include "ui/town/shop_panel.h"
void Shop_PopulateItemGrid(struct Shop *panel)
{
    s32 row;
    s32 column;
    s32 slot;
    s32 kind;
    AnimSprite_SelectGlyph(&panel->display.sprites[SCENE_PANEL_HEADING],
                           &panel->display.widgetResource, 0x63);
    for (row = 0; row < 4; row++) {
        for (column = 0; column < 4; column++) {
            slot = row * 4 + column;
            kind = Inventory_GetItemId(slot);
            if (kind >= 0) {
                panel->display.sprites[SCENE_PANEL_INVENTORY + slot].flags &= ~1;
                Anim_LoadKeyframe(&panel->display.sprites[SCENE_PANEL_INVENTORY + slot],
                                  &panel->display.gridResource,
                                  (u16)Selection_GetDisplayFrame(kind), 1);
            } else
                panel->display.sprites[SCENE_PANEL_INVENTORY + slot].flags |= 1;
            SceneHud_SetKeyframePaletteBank(&panel->display.sprites[SCENE_PANEL_INVENTORY + slot],
                                            0x373);
        }
    }
    for (row = 0; row < 2; row++) {
        for (column = 0; column < 4; column++) {
            slot = row * 4 + column;
            kind = panel->catalog[slot + panel->page * 8];
            if (kind >= 0) {
                s32 currency;
                panel->display.sprites[SCENE_PANEL_CATALOG + slot].flags &= ~1;
                Anim_LoadKeyframe(&panel->display.sprites[SCENE_PANEL_CATALOG + slot],
                                  &panel->display.gridResource,
                                  (u16)Selection_GetDisplayFrame(kind), 1);
                currency = gGameState->solarBankBalance;
                if (currency < (s32)SceneItemValue_GetItemBaseValue(kind))
                    SceneHud_SetKeyframePaletteBank(
                        &panel->display.sprites[SCENE_PANEL_CATALOG + slot], 0x374);
                else
                    SceneHud_SetKeyframePaletteBank(
                        &panel->display.sprites[SCENE_PANEL_CATALOG + slot], 0x373);
            } else
                panel->display.sprites[SCENE_PANEL_CATALOG + slot].flags |= 1;
        }
    }
    for (slot = 0; slot < 8; slot++)
        panel->display.sprites[SCENE_PANEL_EQUIPPED_MARKS + slot].flags |= 1;
}
