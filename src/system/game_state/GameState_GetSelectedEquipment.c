#include "global.h"
#include "system/game_state/game_state.h"
// Returns the slots88 entry at the selected equipment index (slots filled by GameState_AddEquipment)

s16 GameState_GetSelectedEquipment(void)
{
    return *(gGameState->selected + gGameState->slots88);
}
