#include "global.h"
#include "system/game_state/game_state.h"

void Frame_SetInventorySlot(s32 slot, s32 value);

/* Puts value in the first free one of the twelve frame slots (s16 at game
   state +0x4C0); 0 when all are taken. */
u32 Frame_Add(s32 value)
{
    s32 i;
    for (i = 0; i < 12; i++) {
        if (*(i + gGameState->frameIds) == 0) {
            Frame_SetInventorySlot(i, value);
            return 1;
        }
    }
    return 0;
}
