#include "global.h"
#include "player/player.h"

s32 Player_RequestTimedReset(struct Player *p, u32 timer)
{
    if (p->kind != PLAYER_KIND_CONTROLLED)
        return 0;
    if (p->positionResetTimer && p->state == 0x15 && p->positionResetCounter == 1) {
        p->positionResetRequested = 1;
        return 0;
    }
    p->positionResetTimer = timer;
    p->positionResetRequested = 1;
    return 1;
}
