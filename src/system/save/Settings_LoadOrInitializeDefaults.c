#include "global.h"
#include "link/session/default_settings.h"
u8 Save_ReadHeader(void);
void Settings_LoadOrInitializeDefaults(void)
{
    if (gSessionState) {
        u8 result = Save_ReadHeader();
        if (result == 0) {
            Settings_UseDefaults();
        }
    }
}
