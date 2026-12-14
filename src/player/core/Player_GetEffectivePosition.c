#include "player/cues/player_cue_coordinates.h"
#include "global.h"
#include "player/player.h"

struct ContactPosition *Player_GetEffectivePosition(u32 i)
{
    struct Player *p = gPlayers[i];
    if (p == 0)
        return 0;
    if (p->tetherMode == 0x26 || p->tetherMode == 0xc)
        return &PlayerCue_Coordinates(p)->alternatePosition;
    return &p->body.position;
}
