#include "global.h"
#include "player/player.h"
#include "system/game_state/game_state.h"
#include "ui/town/shop_item_values.h"
void Player_BeginDescriptorAction(struct Player *, struct SceneValueEquipment *);
void Player_BeginIndexedAction(struct Player *, s32);
void Player_SetWeaponMode(struct Player *, s32);
s32 Frame_GetAction(s32);
s32 Lens_GetInventorySlot(s32);
void Player_RefreshActionEquipment(struct Player *p)
{
    if (p->actionMode != PLAYER_MODE_SABATA && p->slot == 0) {
        if (gGameState->itemSlot <= 7) {
            if (*(gGameState->equippedSlots + gGameState->itemSlot) >= 0)
                Player_BeginDescriptorAction(
                    p, Inventory_GetEquipmentEntry(
                           *(gGameState->equippedSlots + gGameState->itemSlot)));
        } else {
            if (*(gGameState->equippedSlots + gGameState->itemSlot) >= 0) {
                Player_BeginIndexedAction(
                    p, Frame_GetAction(*(gGameState->equippedSlots + gGameState->itemSlot)));
                Player_SetWeaponMode(p, Lens_GetInventorySlot(*(gGameState->equippedLensSlots +
                                                                gGameState->selectedLensSlot)));
            } else
                Player_BeginDescriptorAction(p, 0);
        }
    } else {
        Player_BeginIndexedAction(p, 13);
    }
}
