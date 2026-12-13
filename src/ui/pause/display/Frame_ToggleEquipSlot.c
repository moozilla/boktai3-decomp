#include "ui/widgets/scene_input_navigation.h"
#include "global.h"
#include "system/game_state/game_state.h"

/* Adds or removes an entry in the 8-entry frame list */

s32 Frame_GetAction(s32);
s32 Frame_IsInventorySlotEquipped(s32);
void Sound_PlaySong(u32);

s32 Frame_ToggleEquipSlot(struct SceneInputGridView *grid)
{
    s32 buf[8];
    s32 slot, i, n, sel;

    slot = grid->cursorY * 3 - 2;
    slot += grid->cursorX;
    if (!Frame_GetAction(slot)) {
        Sound_PlaySong(0x192);
        return 0;
    }
    if (Frame_IsInventorySlotEquipped(slot)) {
        n = 0;
        for (i = 0; i <= 7; i++) {
            buf[i] = *(gGameState->equippedSlots + i + 8);
            if (buf[i] > -1)
                n++;
        }
        if (n > 1) {
            n = 0;
            for (i = 0; i <= 7; i++) {
                if (buf[i] == slot) {
                    s16 *cur = &gGameState->itemSlot;
                    if (*cur > 7) {
                        if (n == *cur - 8)
                            *cur = 8;
                        else if (n < *cur - 8)
                            (*cur)--;
                    }
                } else {
                    *(gGameState->equippedSlots + n + 8) = buf[i];
                    n++;
                }
            }
            for (; n <= 7; n++)
                *(gGameState->equippedSlots + n + 8) = -1;
            Sound_PlaySong(0xdd);
        } else {
            Sound_PlaySong(0x192);
            return 0;
        }
    } else {
        n = 0;
        sel = -1;
        for (i = 0; i <= 11; i++) {
            if (i == slot) {
                if (n > 7) {
                    Sound_PlaySong(0x192);
                    return 0;
                }
                buf[n] = i;
                sel = n + 8;
                n++;
            } else if (Frame_IsInventorySlotEquipped(i)) {
                if (n > 7) {
                    Sound_PlaySong(0x192);
                    return 0;
                }
                buf[n] = i;
                n++;
            }
        }
        if (sel < 0) {
            Sound_PlaySong(0x192);
            return 0;
        }
        for (; n <= 7; n++)
            buf[n] = -1;
        for (i = 0; i <= 7; i++)
            *(gGameState->equippedSlots + i + 8) = buf[i];
        gGameState->itemSlot = sel;
        Sound_PlaySong(0xdd);
    }
    return 1;
}
