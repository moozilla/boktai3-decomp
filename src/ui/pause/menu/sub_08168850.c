#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "player/player.h"
#include "system/game_state/game_state.h"

struct SceneValueEquipment *Inventory_GetEquipmentEntry(u32);
u8 *GameState_GetUnlockDescriptor(s32);

void sub_08168850(struct SceneHudState *p)
{
    s32 count = 0;
    s32 i;
    struct SceneHudSecondaryOption *rec;

    i = 0xf4d;
    *(u8 *)((u8 *)p + i) = count;
    *(u8 *)&p->selection = 0xff;
    if (p->actionOwner->actionMode != 6) {
        struct GameState **state;
        u8 *equipmentCount;
        u32 equipmentType;
        i = 0;
        state = (struct GameState **)0x02000710;
        equipmentType = 0;
        rec = ((struct SceneHudSecondaryView *)p)->options;
        equipmentCount = &p->equipmentOptionCount;
        for (; i < 8; i++) {
            u8 *q = (u8 *)*state;
            s16 *slot;
            q += i * 2;
            slot = ((struct GameState *)q)->inventory;
            if (*slot >= 0) {
                struct SceneValueEquipment *e = Inventory_GetEquipmentEntry(*slot);
                struct GameState *gs;
                rec->value = i;
                gs = *state;
                rec->unlockIndex = *(gs->inventory + i);
                rec->actionValue = (s32)e;
                rec->icon = e->kind;
                rec->enabled = equipmentType;
                if (i == (s16)gs->unk50)
                    p->selection = count;
                rec++;
                count++;
                (*equipmentCount)++;
                state = (struct GameState **)0x02000710;
            }
        }
        {
            struct GameState **unlockState;
            u32 noAction;
            i = 0;
            unlockState = (struct GameState **)0x02000710;
            noAction = 0;
            rec = (struct SceneHudSecondaryOption *)(count * sizeof(*rec) +
                                                     (u32)((struct SceneHudSecondaryView *)p)
                                                         ->options);
            for (; i < 8; i++) {
                u8 *q = (u8 *)*unlockState;
                s16 *slot = ((struct GameState *)(i * 2 + (u32)q))->inventory + 8;
                if (*slot >= 0) {
                    u8 *e = GameState_GetUnlockDescriptor(*slot);
                    s32 slotId = i + 8;
                    struct GameState *gs;
                    rec->value = slotId;
                    gs = *unlockState;
                    rec->unlockIndex = (gs->inventory + 8)[i];
                    rec->actionValue = noAction;
                    rec->icon = *e;
                    rec->enabled = 1;
                    if (slotId == (s16)gs->unk50)
                        p->selection = count;
                    rec++;
                    count++;
                }
            }
        }
        if (p->selection == -1) {
            if ((s16)(*(struct GameState **)0x02000710)->unk50 <= 7)
                p->selection = 0;
            else
                p->selection = p->equipmentOptionCount;
        }
    } else {
        struct SceneHudSecondaryOption *only = ((struct SceneHudSecondaryView *)p)->options;
        only->value = 3;
        only->unlockIndex = 0;
        only->actionValue = (s32)&p->alternateEquipment;
        p->selection = 0;
        count = 1;
    }
    p->secondaryCount = count;
    for (; count < 16; count++) {
        struct SceneHudSecondaryOption *empty =
            &((struct SceneHudSecondaryView *)p)->options[count];
        empty->value = -1;
        empty->unlockIndex = -1;
        empty->actionValue = 0;
    }
}
