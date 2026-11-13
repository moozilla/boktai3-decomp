#include "challenge_records.h"
#include "game_state.h"

void GameState_RecordChallengeRank(u32 a, u32 b)
{
    if (a <= 0xb && b <= 5) {
        u8 *g = (u8 *)gGameState;
        if (*(s16 *)(g + a * 2 + (u32)&((struct GameState *)0)->unk800) == -1)
            *(s16 *)(g + a * 2 + (u32)&((struct GameState *)0)->unk800) = b;
        else if (*(s16 *)(g + a * 2 + (u32)&((struct GameState *)0)->unk800) > (s32)b)
            *(s16 *)(g + a * 2 + (u32)&((struct GameState *)0)->unk800) = b;
    }
}
