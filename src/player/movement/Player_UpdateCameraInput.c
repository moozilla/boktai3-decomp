#include "global.h"
#include "player/player.h"
s32 Player_IsActionAllowed(struct Player *, s32);
void Player_BeginDirectionalCameraOffset(struct Player *);
void Player_UpdateCameraOffset(struct Player *);
void Player_RestoreCameraFollow(struct Player *);
void Player_UpdateCameraInput(struct Player *p, s32 action)
{
    if ((p->inputKeys->held & R_BUTTON) && Player_IsActionAllowed(p, action)) {
        if ((p->actionMode == PLAYER_MODE_NORMAL || p->actionMode == PLAYER_MODE_SOL_TRANCE ||
             p->actionMode == PLAYER_MODE_DARK_TRANCE || p->actionMode == PLAYER_MODE_SABATA) &&
            p->state == 4)
            Player_BeginDirectionalCameraOffset(p);
        else
            Player_UpdateCameraOffset(p);
    } else {
        if (p->cameraOffsetActive != 0)
            Player_RestoreCameraFollow(p);
    }
    p->cameraInputProcessed = 1;
}
