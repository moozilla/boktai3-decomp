#include "global.h"
#include "player/player.h"

void Player_SetPendingObject(struct Player *p, struct SceneVec *target)
{
    p->terrainTarget = target;
    p->terrainClampApplied = 1;
}
