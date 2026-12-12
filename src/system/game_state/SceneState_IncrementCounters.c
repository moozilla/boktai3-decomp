#include "system/game_state/enemy_defeats.h"

void SceneState_IncrementCounters(void)
{
    EnemyDefeats_RecordTotals();
    EnemyDefeats_RecordType(0x800, &gGameState->defeats.counter55E);
}
