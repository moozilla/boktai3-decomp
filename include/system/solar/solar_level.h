#ifndef GUARD_SYSTEM_SOLAR_SOLAR_LEVEL_H
#define GUARD_SYSTEM_SOLAR_SOLAR_LEVEL_H

#include "system/game_state/game_state.h"

static inline s32 Solar_ReadLevel(void)
{
    return gGameState->sunLevel;
}

#endif
