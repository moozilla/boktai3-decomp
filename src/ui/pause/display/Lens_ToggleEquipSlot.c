#include "ui/widgets/scene_input_navigation.h"
#include "global.h"
#include "system/game_state/game_state.h"

/* Adds or removes an inventory slot from the 8-entry equipped list */

s32 Lens_GetInventorySlot(s32);
s32 Lens_IsInventorySlotEquipped(s32);
void Sound_PlaySong(u32);

void Lens_ToggleEquipSlot(struct SceneInputGridView *grid)
{
    s32 buf[8];
    s32 slot, i, n, sel;

    slot = grid->cursorY * 2 + grid->cursorX;
    if (Lens_GetInventorySlot(slot) == -1) {
        Sound_PlaySong(0x192);
        return;
    }
    if (Lens_IsInventorySlotEquipped(slot)) {
        n = 0;
        for (i = 0; i <= 7; i++) {
            buf[i] = *(gGameState->equippedLensSlots + i);
            if (buf[i] > -1)
                n++;
        }
        if (n > 1) {
            n = 0;
            for (i = 0; i <= 7; i++) {
                if (buf[i] == slot) {
                    s16 *cur = &gGameState->selectedLensSlot;
                    if (n == *cur)
                        *cur = 0;
                    else if (n < *cur)
                        (*cur)--;
                } else {
                    *(gGameState->equippedLensSlots + n) = buf[i];
                    n++;
                }
            }
            for (; n <= 7; n++)
                *(gGameState->equippedLensSlots + n) = -1;
            Sound_PlaySong(0xdd);
        } else {
            Sound_PlaySong(0x192);
            return;
        }
    } else {
        for (i = 0; i <= 7; i++)
            buf[i] = *(gGameState->equippedLensSlots + i);
        n = 0;
        sel = -1;
        for (i = 0; i <= 7; i++) {
            if (i == slot) {
                if (n > 7) {
                    Sound_PlaySong(0x192);
                    return;
                }
                buf[n] = i;
                sel = n++;
            } else if (Lens_IsInventorySlotEquipped(i)) {
                if (n > 7) {
                    Sound_PlaySong(0x192);
                    return;
                }
                buf[n] = i;
                n++;
            }
        }
        if (sel < 0) {
            Sound_PlaySong(0x192);
        } else {
            for (; n <= 7; n++)
                buf[n] = -1;
            for (i = 0; i <= 7; i++)
                *(gGameState->equippedLensSlots + i) = buf[i];
            gGameState->selectedLensSlot = sel;
            Sound_PlaySong(0xdd);
        }
    }
}
