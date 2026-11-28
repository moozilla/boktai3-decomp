#include "global.h"
#include "player/player.h"

s32 Player_TestAttachmentFlags(struct Player *p, s32 mask)
{
    if (p->tetherStatusFlags & mask)
        return 1;
    return 0;
}
