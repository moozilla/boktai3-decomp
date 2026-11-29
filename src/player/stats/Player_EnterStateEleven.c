#include "global.h"
#include "player/player.h"

void Player_NotifyActionInterruption(struct Player *);
void ActorSequence_Begin(struct Player *, s32, s32);

s32 Player_EnterStateEleven(void)
{
    struct Player *p = gPlayers[0];

    if (p != 0) {
        Player_NotifyActionInterruption(p);
        ActorSequence_Begin(p, 0xB, 0);
    }
    return 0;
}
