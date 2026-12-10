#include "global.h"
#include "link/session/session_save.h"
#include "system/game_state/game_state_text.h"
u8 Save_ReadHeader(void);
void Settings_LoadOrInitializeDefaults(void)
{
    if (gSessionState) {
        u8 r = Save_ReadHeader();
        if (r == 0) {
            GameState_SetCharacterDelay(5);
            SessionSave_SetSolarBaseline(230, gSessionState);
            gSessionState->selectedSlot = r;
            gSessionState->saveRequested = r;
            gSessionState->unknownA = r;
        }
    }
}
