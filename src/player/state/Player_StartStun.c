#include "global.h"
#include "player/player.h"
// wrapper Player_TryStartStun(p duration 0)
s32 Player_TryStartStun(struct Player *, s32, s32);

s32 Player_StartStun(struct Player *p, s32 duration)
{
    return Player_TryStartStun(p, duration, 0);
}
