#include "global.h"
#include "system/game_state/game_state.h"

s16 GameState_GetSelectedEquipment(void)
{
    return GameState_SelectedEquipmentId(gGameState);
}
