#include "challenge_records.h"

s32 GameState_GetChallengeBestRank(u32 i)
{
    s32 r;
    if (i <= 11)
        r = *(s16 *)(i * 2 + (u8 *)gGameState + (u32)&((struct GameState *)0)->unk800);
    else
        r = 0;
    return r;
}
