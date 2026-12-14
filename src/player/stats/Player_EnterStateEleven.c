#include "global.h"
#include "player/player.h"

void Player_NotifyActionInterruption(struct Player *);
void Player_EnterState(struct Player *, s32, s32);

s32 Player_EnterStateEleven(void)
{
    struct Player *p = gPlayers[0];

    if (p != 0) {
        Player_NotifyActionInterruption(p);
        Player_EnterState(p, 0xB, 0);
    }
    return 0;
}
