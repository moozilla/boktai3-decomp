#include "global.h"
#include "player/player.h"
#include "system/game_state/game_state.h"

void Player_SetPositionAndSave(struct Player *p, struct SceneVec *position)
{
    struct SceneVec saved = *position;
    p->position = saved;
    p->colliderPosition = saved;
    p->animation.position = *(struct ContactPosition *)&saved;
    *(u16 *)&gGameState->positionX = position->x;
    *(u16 *)&gGameState->positionY = position->y;
    *(u16 *)&gGameState->positionZ = position->z;
}
