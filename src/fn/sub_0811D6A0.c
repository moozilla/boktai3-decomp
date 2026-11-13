#include "challenge_records.h"
void GameState_SetChallengeValueFromScript(void)
{
    s32 m = -1;
    s32 value;
    if (Script_GetKeywordValue(0x63, m) >= 0 && (value = Script_GetKeywordValue(0x74, m)) >= 0)
        GameState_SetResultTimer(value);
}
