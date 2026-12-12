#include "link/wireless/wireless_trade_menu.h"
#include "engine/math/random.h"
#include "system/game_state/game_state.h"
#include "engine/ram.h"
#include "player/player.h"

s32 Mod(s32, s32);
void Inventory_GetEquippedDescriptor(u32, void *);
s32 Frame_GetAction(s32);
void Lens_Equip(s32, s32);
void Lens_ClearEquippedSlot(u32);

static inline void WirelessGameMenu_SelectFirstSlot(s16 *slot)
{
    *slot = 0;
}

/* Draw two swords and two frames. If the draw leaves a vacancy and
 * lacks the default type, fill the first vacancy from inventory slot zero. */
void WirelessGameMenu_InitItemChoices(struct WirelessGameExchange *menu)
{
    enum { SWORD_CHOICES = 16, FRAME_CHOICES = 8 };
    struct PlayerActionDescriptor descriptor;
    s32 start, slot, candidate, item;
    s32 hasEmptySlot, hasDefault;
    u16 step;
    u32 available;

    if (!menu->itemCount || !menu->extraItemCount)
        return;

    for (slot = 0; slot < 8; slot++)
        *(gGameState->equippedSlots + slot) = -1;
    start = Mod(gSceneEffectPalettePhase, menu->itemCount);

    hasEmptySlot = 0;
    hasDefault = 0;
    available = menu->itemMask;
    for (slot = 0; slot < 2; slot++) {
        for (candidate = start; candidate < start + SWORD_CHOICES; candidate++) {
            item = candidate & (SWORD_CHOICES - 1);
            if (available & (1 << item)) {
                *(gGameState->equippedSlots + slot) = item;
                available &= ~(1 << item);
                start = candidate;
                break;
            }
        }
        if (*(gGameState->equippedSlots + slot) < 0) {
            hasEmptySlot = 1;
        } else {
            Inventory_GetEquippedDescriptor(slot, &descriptor);
            if (descriptor.kind == 0)
                hasDefault = 1;
        }
        step = Random_NextSample() & (SWORD_CHOICES - 1);
        start += step;
    }
    if (hasEmptySlot && !hasDefault) {
        for (slot = 0; slot < 2; slot++) {
            if (*(gGameState->equippedSlots + slot) < 0) {
                *(gGameState->equippedSlots + slot) = 0;
                break;
            }
        }
    }

    for (slot = 0; slot < 8; slot++)
        *(gGameState->equippedSlots + 8 + slot) = -1;
    start = Mod(gSceneEffectPalettePhase, menu->extraItemCount);

    hasEmptySlot = 0;
    hasDefault = 0;
    available = menu->extraItemMask;
    for (slot = 0; slot < 2; slot++) {
        for (candidate = start; candidate < start + FRAME_CHOICES; candidate++) {
            item = candidate & (FRAME_CHOICES - 1);
            if (available & (1 << item)) {
                *(gGameState->equippedSlots + 8 + slot) = item;
                available &= ~(1 << item);
                start = candidate;
                break;
            }
        }
        if (*(gGameState->equippedSlots + 8 + slot) < 0)
            hasEmptySlot = 1;
        else if (Frame_GetAction(*(gGameState->equippedSlots + 8 + slot)) == 1)
            hasDefault = 1;
        step = Random_NextSample() & (FRAME_CHOICES - 1);
        start += step;
    }
    if (hasEmptySlot && !hasDefault) {
        for (slot = 0; slot < 2; slot++) {
            if (*(gGameState->equippedSlots + 8 + slot) < 0) {
                *(gGameState->equippedSlots + 8 + slot) = 0;
                break;
            }
        }
    }
    WirelessGameMenu_SelectFirstSlot(&gGameState->itemSlot);
    Lens_Equip(0, 0);
    for (slot = 1; slot < 8; slot++)
        Lens_ClearEquippedSlot(slot);
    WirelessGameMenu_SelectFirstSlot(&gGameState->selectedLensSlot);
}
