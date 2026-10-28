#include "global.h"

extern u8 *gPlayers;

void Player_SetTransitionMode(s32 v)
{
    u8 *g = gPlayers;

    if (g != 0) {
        g[0xAC9] = v;
    }
}
