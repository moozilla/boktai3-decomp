#include "global.h"
#include "player/player.h"
// When R is held and the action is allowed applies heading drift (or the facing drift offset) else clears the movement lock

s32 Player_CanUseAction(struct Player *, s32);
void Player_InitFacingDriftOffset(struct Player *);
void ActorMotion_ApplyHeadingDrift(struct Player *);
void Player_ClearMovementLock(struct Player *);

void Player_ProcessCameraDriftInput(struct Player *p, s32 action)
{
    if ((p->inputKeys->held & R_BUTTON) && Player_CanUseAction(p, action)) {
        if ((p->actionMode <= 1 || p->actionMode == PLAYER_MODE_SABATA) && p->state == 4)
            Player_InitFacingDriftOffset(p);
        else
            ActorMotion_ApplyHeadingDrift(p);
    } else if (p->cameraOffsetActive != 0) {
        Player_ClearMovementLock(p);
    }
    p->cameraInputProcessed = 1;
}
