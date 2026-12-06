#include "global.h"
#include "player/player.h"
// Returns the player 0 angle field minus x with a 256 wrap; field meaning tentative
static inline s32 Sub256(s32 x)
{
    return x - 256;
}
s32 Ratatosk_GetPlayerAngleOffset(u32 x)
{
    s32 r;
    if (gPlayers[0]->facingChangeEffects >= (s32)x)
        r = gPlayers[0]->facingChangeEffects - x;
    else
        r = gPlayers[0]->facingChangeEffects - Sub256(x);
    return r;
}
