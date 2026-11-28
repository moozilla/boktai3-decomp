#include "global.h"
#include "player/player.h"

s32 Player_IsInActionTwelveOrThirtyEight(struct Player *p)
{
    u8 mode = p->tetherMode;

    if (mode == 0xC || mode == 0x26)
        return 1;
    return 0;
}
