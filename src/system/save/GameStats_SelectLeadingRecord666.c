#include "system/game_state/game_state.h"
// Returns the index of the largest of the five GameState unk666 values; parallel to GameStats_SelectLeadingCounter
s32 GameStats_SelectLeadingRecord666(void)
{
    s32 best = 0;
    s32 max = -100;
    s32 i;

    for (i = 0; i < 5; i++) {
        s16 value = gGameState->unk666[i];

        if (value > max) {
            max = value;
            best = i;
        }
    }
    return best;
}
