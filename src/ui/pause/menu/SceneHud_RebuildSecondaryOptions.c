#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "player/player.h"
#include "system/game_state/game_state.h"
/* The selector lists swords first, then frames. */

struct SceneValueEquipment *Inventory_GetEquipmentEntry(u32);
u8 *Frame_GetDescriptor(s32);

void SceneHud_RebuildSecondaryOptions(struct SceneHudState *p)
{
    s32 count = 0;
    s32 i;
    struct SceneHudSecondaryOption *rec;

    i = 0xf4d;
    *(u8 *)((u8 *)p + i) = count;
    p->selection = -1;
    if (p->actionOwner->actionMode != PLAYER_MODE_SABATA) {
        struct GameState **state;
        u8 *equipmentCount;
        u32 equipmentType;
        i = 0;
        state = (struct GameState **)0x02000710;
        equipmentType = 0;
        rec = p->secondaryOptions;
        equipmentCount = &p->equipmentOptionCount;
        for (; i < 8; i++) {
            if (*((*state)->equippedSlots + i) >= 0) {
                struct SceneValueEquipment *e =
                    Inventory_GetEquipmentEntry(*((*state)->equippedSlots + i));
                struct GameState *gs;
                rec->value = i;
                gs = *state;
                rec->inventoryIndex = *(gs->equippedSlots + i);
                rec->actionValue = (s32)e;
                rec->icon = e->kind;
                rec->enabled = equipmentType;
                if (i == gs->itemSlot)
                    p->selection = count;
                rec++;
                count++;
                (*equipmentCount)++;
                state = (struct GameState **)0x02000710;
            }
        }
        {
            struct GameState **frameState;
            u32 noAction;
            i = 0;
            frameState = (struct GameState **)0x02000710;
            noAction = 0;
            rec =
                (struct SceneHudSecondaryOption *)(count * sizeof(*rec) + (u32)p->secondaryOptions);
            for (; i < 8; i++) {
                if (*((*frameState)->equippedSlots + i + 8) >= 0) {
                    u8 *e = Frame_GetDescriptor(*((*frameState)->equippedSlots + i + 8));
                    s32 slotId = i + 8;
                    struct GameState *gs;
                    rec->value = slotId;
                    gs = *frameState;
                    rec->inventoryIndex = (gs->equippedSlots + 8)[i];
                    rec->actionValue = noAction;
                    rec->icon = *e;
                    rec->enabled = 1;
                    if (slotId == gs->itemSlot)
                        p->selection = count;
                    rec++;
                    count++;
                }
            }
        }
        if (p->selection == -1) {
            if ((*(struct GameState **)0x02000710)->itemSlot <= 7)
                p->selection = 0;
            else
                p->selection = p->equipmentOptionCount;
        }
    } else {
        struct SceneHudSecondaryOption *only = p->secondaryOptions;
        only->value = 3;
        only->inventoryIndex = 0;
        only->actionValue = (s32)&p->alternateEquipment;
        p->selection = 0;
        count = 1;
    }
    p->secondaryCount = count;
    for (; count < 16; count++) {
        struct SceneHudSecondaryOption *empty = &p->secondaryOptions[count];
        empty->value = -1;
        empty->inventoryIndex = -1;
        empty->actionValue = 0;
    }
}
