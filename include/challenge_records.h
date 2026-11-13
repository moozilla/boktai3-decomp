#ifndef GUARD_CHALLENGE_RECORDS_H
#define GUARD_CHALLENGE_RECORDS_H
#include "game_state.h"
#include "engine.h"
s32 GameRecords_UpdateMinimum(u32, s32);
void GameState_RecordChallengeRank(u32, u32);
void GameState_SetResultTimer(s32);
#endif
