#include "global.h"
#include "engine/math/scene_vec.h"
#include "player/player.h"
// Moves the player 0x80 along X (saving the position) and places the tether a further 0x80 beyond
void Player_SetPositionAndSave(void *, void *);
void TetherActor_CopyPosition(struct SceneVec *);
void TetherActor_SetPosition(struct SceneVec *);

void MovingPlatform_NudgePlayerAndTether(void)
{
    struct SceneVec pos = gPlayers[0]->position;
    pos.x += 0x80;
    Player_SetPositionAndSave(gPlayers[0], &pos);
    TetherActor_CopyPosition(&pos);
    pos.x += 0x80;
    TetherActor_SetPosition(&pos);
}
