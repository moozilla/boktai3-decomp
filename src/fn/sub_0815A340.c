#include "global.h"

extern u8 *gPlayers;

void Player_SetFlag740(void)
{
    u8 *g = gPlayers;

    if (g != 0) {
        g[0x740] = 1;
    }
}
