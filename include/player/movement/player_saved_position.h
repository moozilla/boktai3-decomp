#ifndef GUARD_PLAYER_SAVED_POSITION_H
#define GUARD_PLAYER_SAVED_POSITION_H

#include "system/game_state/game_state.h"
#include "player/player.h"

static inline void Player_SavePositionAndFacing(struct Player *p)
{
    s16 *saved;
    saved = &gGameState->positionX;
    *saved = p->body.position.x;
    saved = &gGameState->positionY;
    *saved = p->body.position.y;
    saved = &gGameState->positionZ;
    *saved = p->body.position.z;
    saved = &gGameState->savedHeading;
    *saved = ((p->facing + 5) & 7) << 5;
}

#endif
