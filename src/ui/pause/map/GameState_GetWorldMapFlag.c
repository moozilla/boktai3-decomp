#include "global.h"
#include "system/game_state/game_state.h"

u32 GameState_GetWorldMapFlag(u32 n)
{
    return gGameState->unk5BC & (1 << n);
}
