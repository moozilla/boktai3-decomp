#include "global.h"

extern u8 *gPlayers;
void Player_NotifyActionInterruption(u8 *);
void ActorSequence_Begin(u8 *, s32, s32);

s32 Player_EnterStateEleven(void)
{
    u8 *g = gPlayers;

    if (g != 0) {
        Player_NotifyActionInterruption(g);
        ActorSequence_Begin(g, 0xB, 0);
    }
    return 0;
}
