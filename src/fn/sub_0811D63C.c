#include "challenge_records.h"
void GameState_RecordChallengeRankFromScript(void)
{
    s32 m = -1;
    u32 a = Script_GetKeywordValue(0x63, m);
    u32 b = Script_GetKeywordValue(0x72, m);
    if (a <= 11 && b <= 4)
        GameState_RecordChallengeRank(a, b);
}
