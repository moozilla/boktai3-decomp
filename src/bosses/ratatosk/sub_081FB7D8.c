#include "global.h"
#include "player/player.h"
static inline s32 Sub256(s32 x)
{
    return x - 256;
}
s32 sub_081FB7D8(u32 x)
{
    s32 r;
    if (gPlayers[0]->facingChangeEffects >= (s32)x)
        r = gPlayers[0]->facingChangeEffects - x;
    else
        r = gPlayers[0]->facingChangeEffects - Sub256(x);
    return r;
}
