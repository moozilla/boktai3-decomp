#include "global.h"
#include "system/game_state/game_state.h"
#include "player/player.h"

void PlayerAction_RefreshFlagState(struct Player *, struct EquipmentFlagState *, s32);

s32 Player_GetCurrentAttribute(s32 i)
{
    struct EquipmentFlagState state;
    s32 total = *((s16 *)gGameState->baseStats + i) + *((s16 *)gGameState->statBonuses + i);
    PlayerAction_RefreshFlagState(0, &state, -1);
    total += (s16)state.bonus[i];
    return total;
}
