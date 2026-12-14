#include "global.h"
#include "player/player.h"
void Player_SetState(struct Player *p, u32 mode, u32 phase)
{
    p->state = mode;
    p->statePhase = phase;
    p->stateFrame = 0;
}
