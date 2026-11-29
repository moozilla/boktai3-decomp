#include "link/session/session_save.h"
void GameState_ClearSessionFlags(void)
{
    if (gSessionState) {
        gSessionState->saveRequested = 0;
        gSessionState->daylightSaving = 0;
        gSessionState->unknownA = 0;
    }
}
