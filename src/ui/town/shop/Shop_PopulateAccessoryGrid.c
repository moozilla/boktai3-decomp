#include "system/inventory/accessory.h"
#include "ui/town/shop_panel.h"
void Shop_PopulateAccessoryGrid(struct Shop *panel)
{
    s32 row;
    struct ShopWidgetFlags *flagsBase;
    s32 nextRow;
    s32 rowSlot;
    u32 cursor;
    s32 column;
    s32 slot;
    s32 kind;
    AnimSprite_SelectGlyph(&panel->display.sprites[SCENE_PANEL_HEADING],
                           &panel->display.widgetResource, 0x66);
    row = 0;
    /* The flags word of each panel sprite, stepped as an array of sprite-sized records. */
    flagsBase = (void *)&panel->display.sprites[0].flags;
    for (; row <= 3; row++) {
        rowSlot = row * 4;
        for (column = 0; column <= 3; column++) {
            struct AnimSprite *animSprite;
            s32 flagIndex;
            slot = rowSlot + column;
            flagIndex = slot + 5;
            kind = *(gGameState->accessoryIds + slot);
            animSprite = &panel->display.sprites[SCENE_PANEL_INVENTORY + slot];
            if ((s16)kind >= 0) {
                flagsBase[flagIndex].flags &= ~1;
                Anim_LoadKeyframe(animSprite, &panel->display.gridResource, (u16)(kind + 289), 1);
            } else
                flagsBase[flagIndex].flags |= 1;
            if (!gAccessoryDefinitions[(s16)kind].baseValue ||
                GameState_IsAccessorySlotEquipped(slot))
                SceneHud_SetKeyframePaletteBank(animSprite, 0x374);
            else
                SceneHud_SetKeyframePaletteBank(animSprite, 0x373);
        }
    }
    for (row = 0; row <= 1;) {
        struct AnimSprite *animSprite;
        struct ShopWidgetFlags *entry;
        u32 flagIndex;
        u32 offset;
        column = 0;
        cursor = row * 4;
        nextRow = row + 1;
        flagIndex = cursor + 21;
        offset = ((row << 3) + cursor) << 5;
        {
            struct AnimSprite *base = &panel->display.sprites[SCENE_PANEL_CATALOG];
            animSprite = (void *)(offset + (u32)base);
        }
        entry = (void *)(flagIndex * 0x60 + (u32)flagsBase);
        do {
            slot = cursor + column;
            kind = panel->catalog[slot + panel->page * 8];
            if (kind >= 0) {
                entry->flags &= ~1;
                Anim_LoadKeyframe(animSprite, &panel->display.gridResource, (u16)(kind + 289), 1);
                if (gGameState->solarBankBalance < gAccessoryDefinitions[kind].baseValue)
                    SceneHud_SetKeyframePaletteBank(animSprite, 0x374);
                else
                    SceneHud_SetKeyframePaletteBank(animSprite, 0x373);
            } else
                entry->flags |= 1;
            entry++;
            animSprite++;
            column++;
        } while (column <= 3);
        row = nextRow;
    }
    {
        struct GameState *state = gGameState;
        struct ContactPosition *position =
            &panel->display.sprites[SCENE_PANEL_EQUIPPED_MARKS].position;
        struct ShopWidgetFlags *entry = &flagsBase[41];
        const s16 *equippedSlots = state->equippedAccessorySlots;
        for (slot = 0; slot < 4; slot++) {
            s32 packed = *equippedSlots;
            if (packed < 0)
                entry->flags |= 1;
            else {
                entry->flags &= ~1;
                position->x = (packed & 3) * 24 + 112;
                position->y = (packed >> 2) * 24 + 32;
            }
            position = (void *)((u8 *)position + 0x60);
            entry++;
            equippedSlots++;
        }
    }
    slot = 4;
    {
        u32 mask = 1;
        struct ShopWidgetFlags *hidden = &flagsBase[45];
    hiddenLoop:
        hidden->flags |= mask;
        hidden++;
        if (++slot <= 7)
            goto hiddenLoop;
    }
}
