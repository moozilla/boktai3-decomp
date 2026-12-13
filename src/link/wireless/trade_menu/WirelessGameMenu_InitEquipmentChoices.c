#include "link/wireless/wireless_trade_menu.h"
#include "engine/math/random.h"
#include "system/game_state/game_state.h"
#include "engine/ram.h"

void GameState_AddEquipment(s32);
s32 Mod(s32, s32);

/* Register the unlock and return its bit for the draw without replacement. */
static inline u32 AddEquipmentChoice(s32 id)
{
    GameState_AddEquipment(id);
    return 1 << id;
}

void WirelessGameMenu_InitEquipmentChoices(struct WirelessGameExchange *menu)
{
    u32 available = 0;
    s32 start, slot, candidate, id;

    gGameState->availableEquipmentMask = available;
    available |= AddEquipmentChoice(0);
    if ((menu->equipmentMask & (1 << 1)) && menu->roundCount > 3)
        available |= AddEquipmentChoice(1);
    if ((menu->equipmentMask & (1 << 2)) && menu->roundCount > 3)
        available |= AddEquipmentChoice(2);
    if (menu->equipmentMask & (1 << 6))
        available |= AddEquipmentChoice(6);
    if (menu->equipmentMask & (1 << 7))
        available |= AddEquipmentChoice(7);
    if (menu->equipmentMask & (1 << 8))
        available |= AddEquipmentChoice(8);
    if (menu->equipmentMask & (1 << 9))
        available |= AddEquipmentChoice(9);
    if (menu->equipmentMask & (1 << 10))
        available |= AddEquipmentChoice(10);
    if (menu->equipmentMask & (1 << 11))
        available |= AddEquipmentChoice(11);

    start = Mod(gSceneEffectPalettePhase, 12);
    for (slot = 0; slot < 4; slot++) {
        *(gGameState->equipmentIds + slot) = -1;
        for (candidate = start; candidate < start + 12; candidate++) {
            id = candidate;
            if (id >= 12)
                id -= 12;
            if (available & (1 << id)) {
                *(gGameState->equipmentIds + slot) = id;
                available &= ~(1 << id);
                start = id;
                break;
            }
        }
        start += Mod(Random_NextSample(), 12);
        if (start >= 12)
            start -= 12;
    }
    gGameState->selectedEquipmentSlot = 0;
}
