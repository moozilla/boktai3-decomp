#include "global.h"
#include "player/player_status_flags.h"
s32 AreaEffect_IsLinkPlayerCovered(struct Player *);
void Player_ResetActionState(struct Player *p)
{
    p->statusFlags = 1;
    if (AreaEffect_IsLinkPlayerCovered(p)) {
        Player_AddStatusFlags(p, 0x10);
    }
    p->effectOffsetX = 0;
    p->effectOffsetY = 0;
    p->effectOffsetZ = 0;
    p->controlFlags = 0;
    p->resetFlags &= 0xfd;
}
