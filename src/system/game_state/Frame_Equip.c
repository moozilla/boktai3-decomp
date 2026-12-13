#include "system/game_state/game_state.h"
void Frame_Equip(s32 id, s32 index)
{
    s32 i;

    for (i = 0; i < 8; i++) {
        if (*(i + &gGameState->equippedSlots[8]) == id)
            *(i + &gGameState->equippedSlots[8]) = -1;
    }
    *(index + &gGameState->equippedSlots[8]) = id;
}
