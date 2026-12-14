#include "global.h"
#include "player/player.h"

void Player_EnterState(struct Player *, u32, u32);

void Player_ResetIdleMotion(struct Player *p)
{
    p->statusFlags &= ~1;
    if (!p->movementModifierActive)
        Player_EnterState(p, 0, 0);
}
