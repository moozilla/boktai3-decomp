#ifndef GUARD_DEFAULT_SETTINGS_H
#define GUARD_DEFAULT_SETTINGS_H

#include "system/game_state/game_state.h"
#include "link/session/session_save.h"

static inline void Settings_UseDefaults(void)
{
    u16 defaultDelay = 5;
    s32 baseline;

    GameState_Store(textDelay, defaultDelay);
    baseline = 230;
    gSessionState->solarBaseline = baseline;
    gSessionState->selectedSlot = 0;
    gSessionState->saveRequested = 0;
    gSessionState->unknownA = 0;
}

#endif
