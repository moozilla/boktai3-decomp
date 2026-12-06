#include "global.h"
#include "system/game_state/game_state.h"
// stores rank into gGameState->unk800[challenge] when unset or better (lower); challenge<=11 rank<=5; called by stage results and GameState_RecordChalle

void GameState_RecordChallengeBestRank(u32 challenge, u32 rank)
{
    if (challenge <= 11 && rank <= 5) {
        if (*(challenge + gGameState->unk800) == -1)
            *(challenge + gGameState->unk800) = rank;
        else if (*(challenge + gGameState->unk800) > (s32)rank)
            *(challenge + gGameState->unk800) = rank;
    }
}
