#include "global.h"
#include "player/player.h"
// returns gPlayers[i]->facing

u8 Player_GetFacingByIndex(s32 i)
{
    return gPlayers[i]->facing;
}
