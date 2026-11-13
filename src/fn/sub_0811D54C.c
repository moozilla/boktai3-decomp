#include "challenge_records.h"
#include "game_state.h"
void GameState_ResetChallengeRecords(void)
{
    s32 i = 0;
    do {
        u8 *g = (u8 *)gGameState;
        *(s32 *)(g + i * 4 + (u32)&((struct GameState *)0)->unk7C8) = -1;
        *(s16 *)(g + i * 2 + (u32)&((struct GameState *)0)->unk800) = -1;
        i++;
    } while (i <= 11);
}
