#include "global.h"
#include "player/attack/player_grab.h"
#include "engine/ram.h"
#include "player/player.h"

void Player_NotifyActionInterruption(struct Player *p)
{
    if (gPlayerGrabTarget != NULL && p->statePhase == 2 && p->state == 12)
        PlayerGrab_Hit(gPlayerGrabTarget, PLAYER_GRAB_RELEASE, 60);
}
