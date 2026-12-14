#include "global.h"
#include "engine/math/scene_vec.h"
#include "player/player.h"
// Moves the player 0x80 along X (saving the position) and places the tether a further 0x80 beyond
void Player_SetPositionAndSave(void *, void *);
void TetherActor_CopyPosition(struct ContactPosition *);
void TetherActor_SetPosition(struct ContactPosition *);

void MovingPlatform_NudgePlayerAndTether(void)
{
    struct ContactPosition pos = gPlayers[0]->body.position;
    pos.x += 0x80;
    Player_SetPositionAndSave(gPlayers[0], &pos);
    TetherActor_CopyPosition(&pos);
    pos.x += 0x80;
    TetherActor_SetPosition(&pos);
}
