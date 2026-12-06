#include "global.h"
#include "player/player.h"
// True when tether mode is 6 and exactly one of player attachment flag 1 and tether status 3 is set; both callers skip platform motion when true. confid

u32 Player_TestAttachmentFlags(struct Player *, u32);
u32 TetherActor_TestStatusFlags(u32);

u32 MovingPlatform_IsMovementBlockedByTether(void)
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
