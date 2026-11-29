#include "global.h"
#include "player/player.h"
s32 Player_TryStartStun(struct Player *, s32, s32);

s32 sub_0815A104(struct Player *p, s32 duration)
{
    return Player_TryStartStun(p, duration, 0);
}
