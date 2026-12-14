#include "ui/town/shop_panel.h"
void Shop_PopulateEquipmentGrid(struct Shop *panel)
{
    s32 column;
    s32 nextRow;
    struct ShopWidgetFlags *flagsBase;
    u32 rowBytes;
    s32 rowSlot;
    s32 row;
    s32 slot;
    s32 kind;
    AnimSprite_SelectGlyph(&panel->display.sprites[SCENE_PANEL_HEADING],
                           &panel->display.widgetResource, 0x65);
    row = 0;
    /* The flags word of each panel sprite, stepped as an array of sprite-sized records. */
    flagsBase = (void *)&panel->display.sprites[0].flags;
    rowBytes = 0;
    do {
        struct AnimSprite *animSprite;
        s32 flagIndex;
        column = 0;
        rowSlot = row * 4;
        {
            struct AnimSprite *base = &panel->display.sprites[SCENE_PANEL_INVENTORY];
            animSprite = (void *)(rowBytes + (u32)base);
        }
        flagIndex = rowSlot + 5;
        do {
            slot = column + rowSlot;
            kind = Inventory_GetEquipmentId(slot);
            if (kind != 255) {
                flagsBase[flagIndex].flags &= ~1;
                Anim_LoadKeyframe(animSprite, &panel->display.gridResource, (u16)(kind + 240), 1);
            } else
                flagsBase[flagIndex].flags |= 1;
            if (Inventory_CanAssignEquipment(slot))
                SceneHud_SetKeyframePaletteBank(animSprite, 0x373);
            else
                SceneHud_SetKeyframePaletteBank(animSprite, 0x374);
            animSprite++;
            flagIndex++;
            column++;
        } while (column <= 3);
        rowBytes += 0x180;
    } while (++row <= 3);
    for (row = 0; row <= 1; row = nextRow) {
        struct AnimSprite *animSprite;
        u32 flagIndex;
        u32 offset;
        column = 0;
        rowSlot = row * 4;
        nextRow = row + 1;
        flagIndex = rowSlot + 21;
        offset = ((row << 3) + rowSlot) << 5;
        {
            struct AnimSprite *base = &panel->display.sprites[SCENE_PANEL_CATALOG];
            animSprite = (void *)(offset + (u32)base);
        }
        do {
            slot = column + rowSlot;
            kind = panel->catalog[slot + panel->page * 8];
            if (kind >= 0) {
                struct SceneValueEquipmentDefinition *definition = Equipment_GetDefinition(kind);
                flagsBase[flagIndex].flags &= ~1;
                Anim_LoadKeyframe(animSprite, &panel->display.gridResource, (u16)(kind + 240), 1);
                if (gGameState->solarBankBalance < definition->baseValue)
                    SceneHud_SetKeyframePaletteBank(animSprite, 0x374);
                else
                    SceneHud_SetKeyframePaletteBank(animSprite, 0x373);
            } else
                flagsBase[flagIndex].flags |= 1;
            flagIndex++;
            animSprite++;
            column++;
        } while (column <= 3);
    }
    {
        const s16 *materials = gGameState->equippedSlots;
        struct ContactPosition *position =
            &panel->display.sprites[SCENE_PANEL_EQUIPPED_MARKS].position;
        struct ShopWidgetFlags *entry = &flagsBase[41];
        s32 i;
        for (i = 0; i < 8; i++) {
            u16 packed = *materials;
            if (*materials < 0)
                entry->flags |= 1;
            else {
                entry->flags &= ~1;
                position->x = (packed & 3) * 24 + 112;
                position->y = (*materials >> 2) * 24 + 32;
            }
            materials++;
            position = (void *)((u8 *)position + 0x60);
            entry++;
        }
    }
}
