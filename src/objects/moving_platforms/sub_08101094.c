#include "global.h"
#include "player/player.h"

u32 Player_TestAttachmentFlags(struct Player *, u32);
u32 TetherActor_TestStatusFlags(u32);

u32 sub_08101094(void)
{
    if (Player_TestAttachmentFlags(gPlayers[0], 1)) {
        if (!TetherActor_TestStatusFlags(3) && gPlayers[0]->tetherMode == 6)
            return 1;
    } else {
        if (TetherActor_TestStatusFlags(3) && gPlayers[0]->tetherMode == 6)
            return 1;
    }
    return 0;
}
