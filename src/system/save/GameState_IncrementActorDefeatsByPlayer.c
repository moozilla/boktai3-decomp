#include "global.h"
#include "system/game_state/game_state.h"
// Increments actorDefeatsByPlayer[index] at GameState+0x884 capped at 9999 (notes: defeat record indexed by player slot)
void GameState_IncrementActorDefeatsByPlayer(s32 index)
{
    u32 base = (u32)gGameState;
    s16 *counter = (s16 *)((index * 2) + base + 0x884);
    u16 v = *counter;
    if (*counter <= 9998)
        *counter = v + 1;
}
