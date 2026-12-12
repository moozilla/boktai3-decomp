#include "global.h"
#include "system/game_state/game_state.h"
#include "engine/engine.h"
void Frame_SetInventorySlot(s32 index, s32 value);
void Frame_Add(s32 value);
void Frame_Equip(s32 value, s32 slot);
/* Script: clears the twelve entries set by Frame_SetInventorySlot, the eight slots at
   +0x78 and +0x50, then -n count, -w count values (nonzero ones go to
   Frame_Add) and -q eight values for Frame_Equip (+0x50 = 8). */
void Frame_LoadFromScript(void)
{
    s32 i, count;
    for (i = 0; i <= 11; i++)
        Frame_SetInventorySlot(i, 0);
    for (i = 0; i <= 7; i++)
        (&gGameState->equippedSlots[8])[i] = -1;
    gGameState->itemSlot = 0;
    if (Script_SeekToKeyword('n'))
        count = Script_GetValue();
    else
        count = 0;
    if (count > 0) {
        if (Script_SeekToKeyword('w')) {
            for (i = 0; i < count; i++) {
                s32 value = Script_GetValue();
                if (value)
                    Frame_Add(value);
            }
        }
        if (Script_SeekToKeyword('q')) {
            gGameState->itemSlot = 8;
            for (i = 0; i <= 7; i++)
                Frame_Equip(Script_GetValue(), i);
        }
    }
}
