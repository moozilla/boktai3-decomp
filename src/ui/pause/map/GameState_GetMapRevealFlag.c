#include "global.h"
#include "engine/engine.h"
#include "system/game_state/game_state.h"

u32 GameState_GetMapRevealFlag(u32 n)
{
    return gGameState->unk5B8 & (1 << n);
}
