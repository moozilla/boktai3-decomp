#include "global.h"
#include "system/game_state/game_state.h"
#include "engine/engine.h"
// Swaps two lens inventory slots and remaps auxiliary slots then rebuilds the auxiliary list and selection
s32 Lens_GetInventorySlot(s32 index);
void Lens_SetInventorySlot(s32 index, s32 value);
s32 Lens_IsInventorySlotEquipped(s32 index);

void Lens_SwapInventorySlots(s32 a, s32 b)
{
    s32 entry = Lens_GetInventorySlot(a);
    s32 i, n, sel;
    s32 list[8];

    Lens_SetInventorySlot(a, Lens_GetInventorySlot(b));
    Lens_SetInventorySlot(b, entry);
    for (i = 0; i <= 7; i++) {
        if (*(gGameState->equippedLensSlots + i) == a)
            *(gGameState->equippedLensSlots + i) = b;
        else if (*(gGameState->equippedLensSlots + i) == b)
            *(gGameState->equippedLensSlots + i) = a;
    }
    n = 0;
    for (i = 0; i <= 7; i++) {
        if (Lens_IsInventorySlotEquipped(i))
            list[n++] = i;
    }
    sel = -1;
    for (i = 0; i < n; i++) {
        if (*(gGameState->equippedLensSlots + gGameState->selectedLensSlot) == list[i]) {
            sel = i;
            break;
        }
    }
    for (; n <= 7; n++)
        list[n] = -1;
    for (i = 0; i <= 7; i++)
        *(gGameState->equippedLensSlots + i) = list[i];
    if ((u32)sel <= 7)
        gGameState->selectedLensSlot = sel;
}
