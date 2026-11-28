#include "global.h"
#include "player/player.h"

s32 Player_IsInActionTwelveOrThirtyEight(struct Player *);

s32 Player_IsSlotInActionTwelveOrThirtyEight(s32 slot)
{
    return Player_IsInActionTwelveOrThirtyEight(gPlayers[slot]);
}
