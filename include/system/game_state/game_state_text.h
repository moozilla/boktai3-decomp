#ifndef GUARD_GAME_STATE_TEXT_H
#define GUARD_GAME_STATE_TEXT_H

#include "system/game_state/game_state.h"

static inline void GameState_SetCharacterDelay(u16 delay)
{
    u16 *setting = &gGameState->unk12;
    *setting = delay;
}

#endif
