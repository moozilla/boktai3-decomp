#include "global.h"
#include "player/player.h"
#include "system/game_state/game_state.h"

extern const struct PlayerIndexedAction gSpecialAttackEntries[];

s32 Player_GetSpecialAttackPower(s32 unused, s32 idx)
{
    return gSpecialAttackEntries[idx].duration + gGameState->level;
}
#define Player_CalculateAlternateActionStat Player_GetSpecialAttackPower
