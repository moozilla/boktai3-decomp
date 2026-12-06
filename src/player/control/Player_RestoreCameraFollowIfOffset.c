#include "global.h"
#include "player/player.h"
// calls Player_RestoreCameraFollow only when cameraOffsetActive is set

void Player_RestoreCameraFollow(struct Player *);

void Player_RestoreCameraFollowIfOffset(struct Player *p)
{
    if (p->cameraOffsetActive != 0)
        Player_RestoreCameraFollow(p);
}
