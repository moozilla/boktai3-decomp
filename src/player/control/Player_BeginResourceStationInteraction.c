#include "global.h"
#include "player/player.h"

void Player_EnterState(struct Player *, s32, s32);

void Player_BeginResourceStationInteraction(struct Player *p, struct ContactPosition *position,
                                            s32 facing)
{
    Player_EnterState(p, 8, 0);
    p->terrainRecoveryCounter = 0;
    p->resourceStationPosition = *position;
    p->resourceStationFacing = facing;
}
