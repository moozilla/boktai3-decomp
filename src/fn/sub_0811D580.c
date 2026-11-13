#include "challenge_records.h"

s32 GameState_GetChallengeBestScore(u32 i)
{
    s32 r;
    if (i <= 11)
        r = *(s32 *)(i * 4 + (u8 *)gGameState + (u32)&((struct GameState *)0)->unk7C8);
    else
        r = -1;
    return r;
}
