#include "global.h"
#include "player/player.h"

s32 Player_IsActiveInLocomotionState(struct Player *p)
{
    u8 mode;
    if (!(p->kind & 1))
        return 0;
    mode = p->tetherMode;
    if (mode > 1 && mode != 3 && (mode != 7 || p->tetherPhase != 0))
        return 0;
    return 1;
}
