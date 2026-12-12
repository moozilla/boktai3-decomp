#include "system/game_state/game_state.h"
void Equipment_AssignUniqueSlot(s32 index, s32 id)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (*(gGameState->equipmentIds + i) == id)
            *(gGameState->equipmentIds + i) = -1;
    }
    *(gGameState->equipmentIds + index) = id;
}
