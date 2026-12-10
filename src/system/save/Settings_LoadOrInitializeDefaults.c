#include "global.h"
#include "link/session/session_save.h"
#include "system/game_state/game_state.h"
u32 Save_ReadHeader(void);
void Settings_LoadOrInitializeDefaults(void)
{
    if (gSessionState) {
        u8 result = Save_ReadHeader();
        if (result == 0) {
            u16 five = 5;
            s32 limit;
            u16 *setting = &gGameState->unk12;
            *setting = five;
            limit = 230;
            gSessionState->solarBaseline = limit;
            gSessionState->selectedSlot = result;
            gSessionState->saveRequested = result;
            gSessionState->unknownA = result;
        }
    }
}
