#include "global.h"
u32 Script_SeekToKeyword(u32);
u32 Script_GetValue(void);
void Camera_SetIsometricOffset(u32, u32);
void Camera_SetScreenOffsetFromScript(void)
{
    if (Script_SeekToKeyword('o')) {
        u32 x = Script_GetValue();
        Camera_SetIsometricOffset(x, Script_GetValue());
    }
}
