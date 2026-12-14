#include "global.h"
#include "player/player.h"

s32 Player_EnterState(struct Player *, u32, u32);

s32 Player_EndState25(struct Player *p)
{
    if (p->kind != PLAYER_KIND_CONTROLLED || p->state != 0x19)
        return -1;
    return Player_EnterState(p, 0, 0);
}
