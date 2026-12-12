#include "global.h"
#include "link/session/default_settings.h"
u8 Save_ReadHeader(void);
void Memory_Clear(void *, s32);
s32 GameState_LoadSessionOrInitDefaults(void)
{
    u8 result = Save_ReadHeader();
    if (!result) {
        if (gSessionState)
            Memory_Clear(gSessionState, sizeof(struct SessionSave));
        Settings_UseDefaults();
    }
    return result;
}
