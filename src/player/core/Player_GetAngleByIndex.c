#include "global.h"
#include "player/player.h"
// returns gPlayers[i]->facingAngle, the facing as a byte angle

u8 Player_GetAngleByIndex(s32 i)
{
    return gPlayers[i]->body.direction;
}
