#include "global.h"
#include "system/game_state/game_state.h"
#include "engine/engine.h"
// Swaps two solar fruit inventory slots and remaps auxiliary slots then rebuilds the auxiliary list and selection
s32 SolarFruit_GetInventorySlot(s32 index);
void SolarFruit_SetInventorySlot(s32 index, s32 value);
s32 SolarFruit_IsInventorySlotEquipped(s32 index);

void SolarFruit_SwapInventorySlots(s32 a, s32 b)
{
    s32 entry = SolarFruit_GetInventorySlot(a);
    s32 i, n, sel;
    s32 list[8];

    SolarFruit_SetInventorySlot(a, SolarFruit_GetInventorySlot(b));
    SolarFruit_SetInventorySlot(b, entry);
    for (i = 0; i <= 7; i++) {
        if (*(gGameState->auxiliarySlots + i) == a)
            *(gGameState->auxiliarySlots + i) = b;
        else if (*(gGameState->auxiliarySlots + i) == b)
            *(gGameState->auxiliarySlots + i) = a;
    }
    n = 0;
    for (i = 0; i <= 7; i++) {
        if (SolarFruit_IsInventorySlotEquipped(i))
            list[n++] = i;
    }
    sel = -1;
    for (i = 0; i < n; i++) {
        if (*(gGameState->auxiliarySlots + gGameState->actionAuxiliarySlot) == list[i]) {
            sel = i;
            break;
        }
    }
    for (; n <= 7; n++)
        list[n] = -1;
    for (i = 0; i <= 7; i++)
        *(gGameState->auxiliarySlots + i) = list[i];
    if ((u32)sel <= 7)
        gGameState->actionAuxiliarySlot = sel;
}
