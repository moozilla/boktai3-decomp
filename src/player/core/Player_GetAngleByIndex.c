#include "global.h"
#include "player/player.h"
// returns gPlayers[i]->unk2D which bosses and NPCs read as the player facing angle

u8 Player_GetAngleByIndex(s32 i)
{
    return gPlayers[i]->unk2D;
}
