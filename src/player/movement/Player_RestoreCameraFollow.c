#include "global.h"
#include "player/player.h"

void Camera_FollowPlayerWithoutCompletion(s32);

void Player_RestoreCameraFollow(struct Player *p)
{
    Camera_FollowPlayerWithoutCompletion(8);
    p->cameraOffsetActive = 0;
}
