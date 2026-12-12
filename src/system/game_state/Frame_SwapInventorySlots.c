#include "global.h"
#include "system/game_state/game_state.h"
#include "engine/engine.h"
// Swaps two frame entries and remaps the secondary slots that reference them then rebuilds the slot list and selection
s32 Frame_GetAction(s32 index);
void Frame_SetInventorySlot(s32 index, s32 value);
s32 Frame_IsInventorySlotEquipped(s32 value);

void Frame_SwapInventorySlots(s32 a, s32 b)
{
    s32 entry = Frame_GetAction(a);
    s32 i, n, sel;
    s32 list[8];
    s32 *p;

    Frame_SetInventorySlot(a, Frame_GetAction(b));
    Frame_SetInventorySlot(b, entry);
    for (i = 0; i <= 7; i++) {
        if (*(i + &gGameState->equippedSlots[8]) == a)
            *(i + &gGameState->equippedSlots[8]) = b;
        else if (*(i + &gGameState->equippedSlots[8]) == b)
            *(i + &gGameState->equippedSlots[8]) = a;
    }
    n = 0;
    for (i = 0, p = list; i <= 11; i++) {
        if (Frame_IsInventorySlotEquipped(i)) {
            *p++ = i;
            n++;
        }
    }
    sel = -1;
    if (gGameState->itemSlot > 7) {
        for (i = 0; i < n; i++) {
            if (*(gGameState->itemSlot + gGameState->equippedSlots) == list[i]) {
                sel = i;
                break;
            }
        }
    }
    for (; n <= 7; n++)
        list[n] = -1;
    for (i = 0; i <= 7; i++)
        *(i + &gGameState->equippedSlots[8]) = list[i];
    if ((u32)sel <= 7)
        *(s16 *)&gGameState->itemSlot = sel + 8;
}
